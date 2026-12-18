#include "dut.h"
#include "../rules_common/sim.h"
#include <algorithm>
#include <utility>
#include <vector>

template<unsigned F>
struct Top : sc_module {
  sc_in<bool> SC_NAMED(clk), SC_NAMED(rst_bar);
  msg_channel<word_t> SC_NAMED(src), SC_NAMED(put), SC_NAMED(head), SC_NAMED(out);
  sc_signal<bool> SC_NAMED(grant);
  edge_fifo<F> SC_NAMED(q);
  dut path;
  const int issue, target, retire;
  const bool expect_extra, expect_early;
  bool checked=false;

  SC_HAS_PROCESS(Top);
  Top(sc_module_name name,bool two,bool cap,int request,int admit,int done,
      bool slack,bool early=false)
    : sc_module(name),path("path",two,F==2,cap),issue(request),target(admit),
      retire(done),expect_extra(slack),expect_early(early) {
    q.clk(clk); q.rst_bar(rst_bar); q.put(put); q.get(head);
    path.clk(clk); path.rst_bar(rst_bar); path.src(src); path.put(put);
    path.head(head); path.out1(out); path.grant(grant);
#ifndef __SYNTHESIS__
    src.disable_spawn_out(); out.disable_spawn_in();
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
    src.vld=false; src.dat=0;
    wait();
    for (unsigned k=0;k<=F;++k) {
      if (k && F==2) wait();
      src.dat=k; src.vld=true;
      do { wait(); } while (!src.rdy);
      src.vld=false;
    }
  }

  void consumer() {
    out.rdy=false; grant=false;
    wait();
    bool done=false;
    for (int t=1;t<=7;++t) {
      out.rdy=t>=issue && !done;
      grant=F==1 || t>=6;          // Fixed finite delay in the two-entry trials
      wait();
      if (out.rdy && out.vld) done=true;
    }
  }

  void monitor() {
    wait(); wait();
    int demand=0, first=0, p=0, d=0, early=0;
    unsigned k=0,r=0;
    bool extra=false, admissions_ok=true;
    for (int t=1;t<=6;++t) {
      const unsigned old=k-r;
      const unsigned staged=unsigned(path.av)+unsigned(path.bv);
      check(old==path.inventory.read() && old==q.used.read()+staged,"old credit inventory");
      check(src.rdy.read()==(q.used.read()<F && (!path.credit_one || old<1)),"old credit gate");
      check(fire(src)==fire(put),"unmatched admission");
      if (out.rdy && !demand) demand=t;
      if (fire(head) || path.shift) {
        if (!out.rdy && !early) early=t;
        if (fire(head)) check(t==2 && head.dat.read()==0,"wrong first move");
      }
      check(fire(head)==(t==2) && path.shift.read()==(path.two && t==3),"movement clock");

      // Classify the admission before applying ANY retirement at this edge.
      if (fire(src)) {
        check(src.dat.read()==k,"Push ordinal");
        if (!k) first=t;
        if (k==F) { p=t; extra=old==F; }
        if (old>=F)
          admissions_ok &= old==F && staged==1 && r==k-F && demand && !d && !path.credit_one;
        ++k;
      }
      if (fire(out)) {
        check(out.dat.read()==0 && !d,"wrong retirement");
        ++r; d=t;
      }
      wait(100,SC_PS);
      check(path.inventory.read()==k-r && q.used.read()+unsigned(path.av)+unsigned(path.bv)==k-r,
            "credit released at movement or missing owner");
      if (t==target) check((d!=0)==(retire<=target),"wrong demand status at cut");
      if (t<6) wait();
    }
    check(first==1 && demand==issue && k==F+1 && p==target && d==retire,"wrong clocks");
    check(extra==expect_extra && admissions_ok,"old-state slack classification");
    check(early==(expect_early ? 2 : 0),"movement audit missed an early transfer");
    // The guide indexes edges from 0. A rank check is local evidence only.
    using rank=std::pair<int,int>;
    const rank pop_rank(std::max(demand,first)-1,1), push_rank(p-1,0);
    check(rank(first-1,0)<pop_rank && pop_rank<push_rank,"rank order");
    std::cout << name() << "  target P" << F << "=" << p << "  D0=" << d
              << "  extra=" << extra << "  local ranks=(" << pop_rank.first << ",1)<("
              << push_rank.first << ",0)  movement audit=" << (early ? "rejected" : "passed") << "\n";
    checked=true;
  }

  void trace(sc_trace_file *tf) {
    const std::string p=std::string(name())+".";
    trace_bus(tf,src,p+"src"); trace_bus(tf,put,p+"put"); trace_bus(tf,head,p+"head");
    trace_bus(tf,out,p+"out"); sc_trace(tf,grant,p+"grant");
    sc_trace(tf,q.used,p+"used"); sc_trace(tf,path.inventory,p+"inventory");
    sc_trace(tf,path.av,p+"av"); sc_trace(tf,path.bv,p+"bv"); sc_trace(tf,path.shift,p+"shift");
  }
};

int sc_main(int argc,char **argv) {
  simulation sim(argc,argv);
  Top<1> a("tie",false,false,1,3,3,true), b("later",true,false,1,3,4,true);
  Top<1> c("limited",true,true,1,5,4,false);
  Top<2> d("forced",false,false,4,5,6,true,true), e("covered",false,false,2,5,6,true);
  sim.bind(a); sim.bind(b); sim.bind(c); sim.bind(d); sim.bind(e);
  sim.start(); sc_start(7,SC_NS);
  return sim.result(a.checked && b.checked && c.checked && d.checked && e.checked);
}
