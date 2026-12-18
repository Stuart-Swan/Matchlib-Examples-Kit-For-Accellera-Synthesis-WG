#include "dut.h"
#include "../rules_common/sim.h"

struct Top : sc_module {
  sc_in<bool> SC_NAMED(clk), SC_NAMED(rst_bar);
  msg_channel<word_t> SC_NAMED(put), SC_NAMED(get);
  sc_signal<bool> SC_NAMED(service);
  edge_fifo<1> SC_NAMED(q);
  dut last;
  const int compute, departure;
  bool checked=false;

  SC_HAS_PROCESS(Top);
  Top(sc_module_name name,bool same,int finish_at,int exit_at)
    : sc_module(name), last("last",same), compute(finish_at), departure(exit_at) {
    last.clk(clk); last.rst_bar(rst_bar); last.service(service); last.in1(get);
    q.clk(clk); q.rst_bar(rst_bar); q.put(put); q.get(get);
    SC_THREAD(producer);
    sensitive << clk.pos();
    reset_signal_is(rst_bar,false);
    SC_THREAD(grant);
    sensitive << clk.pos();
    reset_signal_is(rst_bar,false);
    SC_THREAD(monitor);
    sensitive << clk.pos();
    reset_signal_is(rst_bar,false);
  }

  void producer() {
    put.reset_push(); wait();
    wait(2);
    put.push(37);
  }

  void grant() {
    service=false;
    wait();
    wait(compute-1);
    service=true;
  }

  void monitor() {
    wait(); wait();
    bool present=true, io=false, computed=false;
    unsigned received=0, value=0, steps=0;
    for (int t=1; t<=8; ++t) {
      const bool pop=fire(get), step=last.finish.read(), exit=last.advance.read();
      check(fire(put)==(t==3) && pop==(t==4),"FIFO schedule");
      if (pop) check(get.dat.read()==37,"old FIFO head");
      check(step==(t==compute) && exit==(t==departure),"finish or exit edge");
      // Shadow holding path. Save the predicate before any update. Visit
      // the transfer first, then exit, then the registered computation.
      const bool was_complete=io && computed;
      if (pop) { io=true; received=get.dat.read().to_uint(); }
      const bool move=present && (last.same_edge ? io && computed : was_complete);
      check(move==exit,"wrong advance predicate");
      if (move) present=false;
      if (step) {
        check(present && !computed,"lost or repeated local step");
        value=15; computed=true; ++steps;
      }
      if (t>=4 && t<=departure)
        std::cout << name() << "  edge " << t << "  Pop=" << pop
                  << "  finish=" << step << "  exit=" << exit << "\n";
      wait(100,SC_PS);
      check(last.live.read()==present && last.done.read()==computed &&
            last.retired.read()==io,"holding path disagrees with stage state");
      check(last.received.read()==received && last.result.read()==value,"saved operands");
      check(q.used.read()==unsigned(t==3),"occupancy");
      if (compute==5 && t==5)
        check(!pop && !exit && computed && last.advance,"missing computation-only edge");
      if (compute==6 && t==5)
        check(!pop && !exit && !computed && !last.advance,"idle edge changed eligibility");
      wait();
    }
    check(steps==1 && !present && received==37 && value==15,"final state");
    checked=true;
  }

  void trace(sc_trace_file *tf) {
    const std::string p=std::string(name())+".";
    trace_bus(tf,put,p+"put"); trace_bus(tf,get,p+"get");
    sc_trace(tf,service,p+"service"); sc_trace(tf,last.live,p+"live");
    sc_trace(tf,last.finish,p+"finish"); sc_trace(tf,last.advance,p+"advance");
    sc_trace(tf,last.retired,p+"retired"); sc_trace(tf,last.done,p+"done");
    sc_trace(tf,last.result,p+"result"); sc_trace(tf,last.received,p+"received");
  }
};

int sc_main(int argc,char **argv) {
  simulation sim(argc,argv);
  Top a("compute_only",false,5,6), b("idle",false,6,7);
  Top c("old_ready",false,3,5), d("same_ready",true,3,4), e("same_finish",true,4,5);
  sim.bind(a); sim.bind(b); sim.bind(c); sim.bind(d); sim.bind(e);
  sim.start(); sc_start(12,SC_NS);
  return sim.result(a.checked && b.checked && c.checked && d.checked && e.checked);
}
