#include "dut.h"
#include "../rules_common/small_order.h"
#include <algorithm>
#include <deque>
#include <vector>

struct Top : sc_module {
  sc_in<bool> SC_NAMED(clk), SC_NAMED(rst_bar);
  sc_signal<bool> SC_NAMED(reset);
  msg_channel<word_t> SC_NAMED(put), SC_NAMED(get);
  msg_channel<word_t> SC_NAMED(side_in), SC_NAMED(side_out);
  edge_fifo<1> SC_NAMED(side);
  dut island;
  const bool single, stay;
  bool checked=false;

  SC_HAS_PROCESS(Top);
  Top(sc_module_name name,bool first,bool one=false,bool keep_reset=false)
    : sc_module(name), island("island",first), single(one), stay(keep_reset) {
    island.clk(clk); island.rst_bar(rst_bar); island.reset(reset);
    island.admit(put); island.retire(get);
    side.clk(clk); side.rst_bar(rst_bar); side.put(side_in); side.get(side_out);
#ifndef __SYNTHESIS__
    put.disable_spawn_out(); get.disable_spawn_in(); side_out.disable_spawn_in();
#endif
    SC_THREAD(endpoints);
    sensitive << clk.pos();
    reset_signal_is(rst_bar,false);
    SC_THREAD(neighbor);
    sensitive << clk.pos();
    reset_signal_is(rst_bar,false);
    SC_THREAD(monitor);
    sensitive << clk.pos();
    reset_signal_is(rst_bar,false);
  }

  void endpoints() {
    reset=false; put.vld=false; put.dat=0; get.rdy=false;
    wait();
    for (int t=1; t<=13; ++t) {
      reset=t>=4 && (stay || t<=5);
      // Item 3 is offered up to the reset edge. A restart issues a fresh
      // item, never a late continuation of the old producer's request.
      put.vld=t==1 || (!single && t<=4) || (!stay && t==7);
      put.dat=t<=4 ? t-1 : 8;
      get.rdy=t==4 || (!stay && t>=7);
      wait();
    }
  }

  void neighbor() {
    side_in.reset_push(); side_out.rdy=false;
    wait();
    side_out.rdy=true;
    wait(2);
    side_in.push(0xa0); side_in.push(0xa1);
  }

  std::deque<int> contents() {
    std::deque<int> live;
    if (island.bv) live.push_back(island.b.read().to_int());
    if (island.av) live.push_back(island.a.read().to_int());
    for (unsigned i=0; i<island.used.read() && i<2; ++i)
      live.push_back(island.q[i].read().to_int());
    return live;
  }

  void monitor() {
    wait(); wait();
    std::deque<int> live, lost;
    std::vector<int> admitted, retired;
    const bool first=island.transfer_first;
    small_order graph;             // Single-word projection control
    const unsigned old=1, rst=2, start=4, fresh=8;
    for (int t=1; t<=12; ++t) {
      const bool reset_now=reset.read();
      const bool enter=reset_now && !island.hold;
      const bool p=fire(put), d=fire(get);
      const int neighbor_pop=fire(side_out) ? side_out.dat.read().to_int() : -1;
      check(reset_now==(t>=4 && (stay || t<=5)) && enter==(t==4),"reset schedule");
      check(fire(side_in)==(t==3 || t==5) && fire(side_out)==(t==4 || t==6),"neighbor traffic");
      if (fire(side_out)) check(side_out.dat.read()==(t==4 ? 0xa0 : 0xa1),"neighbor data");
      check(p==(t==1 || (!single && (t==2 || t==3 || (first && t==4))) ||
                (!stay && t==7)), "wrong admission");
      check(d==((first && t==4) || (!stay && t==10)), "wrong retirement");
      if (t==4 && !single) {
        check(contents()==std::deque<int>{0,1,2} && island.used.read()==1 &&
              island.av && island.bv && put.vld && put.dat.read()==3,"old snapshot");
        check(island.move.read()==first && island.capture.read()==first,"shift priority");
      }
      if (t>=5 && (stay || t<=6))
        check(!put.rdy && !get.vld && !put.vld && !island.capture && !island.move,
              "stale valid, request or credit in hold or startup");

      // An independent outer FIFO scoreboard uses only the pin commits.
      if (d) {
        check(!live.empty() && get.dat.read().to_int()==live.front(),"non-head retirement");
        retired.push_back(get.dat.read().to_int());
        if (!live.empty()) live.pop_front();
      }
      if (p) {
        const int x=put.dat.read().to_int();
        check(x==(t==7 ? 8 : t-1),"wrong producer identity");
        admitted.push_back(x); live.push_back(x);
        if (single) {
          graph.commit(x==0 ? old : fresh);
          if (x!=0) graph.link(start,fresh);
        }
      }
      if (enter) {
        lost=live; live.clear();
        if (single) { graph.commit(rst); graph.link(old,rst); }
      }
      wait(100,SC_PS);
      check(island.hold.read()==reset_now && island.start.read()==(!stay && t==6),"hold or START");
      if (single && island.start) { graph.commit(start); graph.link(rst,start); }
      check(island.used.read()<=2 && contents()==live,"physical ownership");
      std::deque<int> disposal;
      for (auto& s:island.discarded) if (s.read()>=0) disposal.push_back(s.read());
      check(disposal==lost,"discarded the wrong words");
      check(admitted.size()==retired.size()+lost.size()+live.size(),"inventory balance");
      if (t==4) {
        std::cout << name() << "  Push(3)=" << p << "  Pop(0)=" << d << "  discarded";
        for (int x:lost) std::cout << " " << x;
        std::cout << "  neighbor Pop=" << neighbor_pop << "\n";
      }
      wait();
    }
    if (single) {
      graph.close();
      check(graph.ideals(old|fresh)==std::set<unsigned>{0,old,old|fresh},"lost reset path");
      check(admitted==std::vector<int>{0,8} && retired==std::vector<int>{8},
            "wrong projected history");
      const bool receive_prefix=retired.size()<=admitted.size() &&
          std::equal(retired.begin(),retired.end(),admitted.begin());
      check(!receive_prefix,"hidden RESET incorrectly preserved the receive-prefix property");
      std::cout << name() << "  hidden reset: Push(0), Push(8), Pop(8)"
                << "  reset-free receive-prefix test fails as expected\n";
    }
    checked=true;
  }

  void trace(sc_trace_file *tf) {
    const std::string p=std::string(name())+".";
    trace_bus(tf,put,p+"put"); trace_bus(tf,get,p+"get");
    trace_bus(tf,side_in,p+"side_in"); trace_bus(tf,side_out,p+"side_out");
    sc_trace(tf,reset,p+"reset"); sc_trace(tf,island.hold,p+"hold");
    sc_trace(tf,island.start,p+"start"); sc_trace(tf,island.used,p+"used");
    sc_trace(tf,island.q[0],p+"head"); sc_trace(tf,island.a,p+"a"); sc_trace(tf,island.b,p+"b");
    sc_trace(tf,island.av,p+"av"); sc_trace(tf,island.bv,p+"bv");
    sc_trace(tf,island.move,p+"move"); sc_trace(tf,island.capture,p+"capture");
    for (unsigned i=0; i<4; ++i) sc_trace(tf,island.discarded[i],p+"lost"+std::to_string(i));
  }
};

int sc_main(int argc,char **argv) {
  simulation sim(argc,argv);
  Top a("reset_only",false), b("transfer_first",true);
  Top c("project",false,true), d("in_hold",false,false,true);
  sim.bind(a); sim.bind(b); sim.bind(c); sim.bind(d);
  sim.start(); sc_start(16,SC_NS);
  return sim.result(a.checked && b.checked && c.checked && d.checked);
}
