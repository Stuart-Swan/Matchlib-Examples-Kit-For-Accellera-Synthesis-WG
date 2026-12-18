#include "dut.h"
#include "../rules_common/sim.h"
#include <deque>
#include <vector>

struct Top : sc_module {
  sc_in<bool> SC_NAMED(clk), SC_NAMED(rst_bar);
  msg_channel<word_t> SC_NAMED(data), SC_NAMED(head), SC_NAMED(out);
  msg_channel<word_t> SC_NAMED(start), SC_NAMED(cmd);
  edge_fifo<1> SC_NAMED(q), SC_NAMED(control);
  dut path;
  sc_signal<unsigned> SC_NAMED(returned);
  const bool use_start;
  bool checked=false;

  SC_HAS_PROCESS(Top);
  Top(sc_module_name name,bool lazy,bool token)
    : sc_module(name),path("path",lazy),use_start(token) {
    q.clk(clk); q.rst_bar(rst_bar); q.put(data); q.get(head);
    control.clk(clk); control.rst_bar(rst_bar); control.put(start); control.get(cmd);
    path.clk(clk); path.rst_bar(rst_bar); path.head(head); path.tail(out);
#ifndef __SYNTHESIS__
    out.disable_spawn_in();           // The retiring process owns the demand.
#endif
    SC_THREAD(producer);
    sensitive << clk.pos();
    reset_signal_is(rst_bar,false);
    SC_THREAD(consumer);
    sensitive << clk.pos();
    reset_signal_is(rst_bar,false);
    SC_THREAD(monitor);
    sensitive << clk.pos();
    reset_signal_is(rst_bar,false);
  }

  void producer() {
    data.reset_push(); start.reset_push(); returned=0;
    wait();
    data.push(10); returned=1;
    data.push(11); returned=2;
    if (use_start) start.push(99);
    else data.push(12);
    returned=3;
  }

  void consumer() {
    cmd.reset_pop(); out.rdy=false;
    wait();
    if (use_start) {
      const word_t token=cmd.pop();
      check(token==99,"wrong start token");
    } else wait(6);
    out.rdy=true;
    for (int i=0; i<(use_start ? 2 : 3); ++i) {
      do { wait(); } while (!out.vld);
      check(out.dat.read()==unsigned(10+i),"wrong consumer word");
    }
    out.rdy=false;
  }

  void monitor() {
    wait(); wait();
    using seq=std::vector<int>;
    seq pushes, pops, starts, takes, captures;
    std::deque<unsigned> outstanding;
    unsigned peak=0;
    int first=0;
    for (int t=1; t<=17; ++t) {
      if (out.rdy && !first) first=t;
      if (fire(start)) { starts.push_back(t); check(start.dat.read()==99,"start byte"); }
      if (fire(cmd)) takes.push_back(t);
      if (fire(head)) {
        if (path.lazy) check(out.rdy && !path.av && !out.vld,"moved without own demand");
        captures.push_back(t);
      }
      if (fire(out)) {
        check(!outstanding.empty() && out.dat.read()==outstanding.front(),"FIFO order");
        if (!outstanding.empty()) outstanding.pop_front();
        pops.push_back(t);
      }
      if (fire(data)) {
        check(data.dat.read()==10+pushes.size(),"producer order");
        outstanding.push_back(data.dat.read().to_uint()); pushes.push_back(t);
      }
      if (t>=2 && pushes.size()==1)
        check(data.vld && data.dat.read()==11,"blocked b must remain offered");
      wait(100,SC_PS);
#ifdef __SYNTHESIS__
      check(returned.read()==pushes.size()+starts.size(),"serial call return before admission");
#else
      // The first output buffer has accepted 10 before edge 1. Its
      // release admits 11 into that buffer and the next port can run.
      const unsigned calls=use_start ? 3u : unsigned(2+(pushes.size()>=2));
      check(returned.read()==calls,"buffered call return timing");
#endif
      std::deque<unsigned> live;
      if (out.vld) live.push_back(out.dat.read().to_uint());
      if (path.av) live.push_back(path.a.read().to_uint());
      if (q.used.read()) live.push_back(q.data[0].read().to_uint());
      check(live==outstanding,"owner or inventory changed during movement");
      if (live.size()>peak) peak=live.size();
      if (path.lazy) check(unsigned(out.vld)+unsigned(path.av)<=1,"two lazy residents");
      wait();
    }
    if (!use_start) {
      check(first==7 && starts.empty() && takes.empty(),"independent demand");
      if (path.lazy) {
        check(pushes==seq{1,8,11} && captures==seq{7,10,13} && pops==seq{9,12,15},
              "lazy singleton timing");
        check(peak==2,"lazy inventory bound");
      } else {
        check(pushes==seq{1,3,5} && captures==seq{2,4,9} && pops==seq{7,9,11},
              "ordinary singleton timing");
        check(peak==3,"unused ordinary storage");
      }
    } else {
#ifdef __SYNTHESIS__
      if (path.lazy) {
        check(pushes==seq{1} && starts.empty() && takes.empty() && captures.empty() &&
              pops.empty() && !first && returned.read()==1,"lost serial wait cycle");
        check(q.used.read()==1 && !path.av && !out.vld && !out.rdy && data.vld &&
              !start.vld && cmd.rdy,"wrong blocked endpoints");
      } else {
        check(pushes==seq{1,3} && starts==seq{4} && takes==seq{5} && first==6 &&
              captures==seq{2,4} && pops==seq{6,8},"ordinary serial start");
      }
#else
      check(starts==seq{2} && takes==seq{3} && first==4,"buffered start timing");
      if (path.lazy)
        check(pushes==seq{1,5} && captures==seq{4,7} && pops==seq{6,9},"buffered lazy start");
      else
        check(pushes==seq{1,3} && captures==seq{2,4} && pops==seq{4,6},"buffered ordinary start");
#endif
    }
    std::cout << name() << "  admissions=" << pushes.size() << "  peak=" << peak
              << "  start=" << (starts.empty()?0:starts[0]) << "  first demand=" << first
              << "  retirements=" << pops.size() << "\n";
    checked=true;
  }

  void trace(sc_trace_file *tf) {
    const std::string p=std::string(name())+".";
    trace_bus(tf,data,p+"data"); trace_bus(tf,head,p+"head"); trace_bus(tf,out,p+"out");
    trace_bus(tf,start,p+"start"); trace_bus(tf,cmd,p+"cmd");
    sc_trace(tf,path.av,p+"av"); sc_trace(tf,path.a,p+"a"); sc_trace(tf,path.move,p+"move");
    sc_trace(tf,q.used,p+"used"); sc_trace(tf,returned,p+"returns");
  }
};

int sc_main(int argc,char **argv) {
  simulation sim(argc,argv);
  Top a("ordinary",false,false), b("lazy",true,false);
  Top c("ordinary_start",false,true), d("lazy_start",true,true);
  sim.bind(a); sim.bind(b); sim.bind(c); sim.bind(d);
  sim.start(); sc_start(21,SC_NS);
  return sim.result(a.checked && b.checked && c.checked && d.checked);
}
