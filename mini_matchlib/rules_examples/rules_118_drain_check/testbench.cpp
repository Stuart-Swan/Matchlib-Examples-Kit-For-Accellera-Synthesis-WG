#include "dut.h"
#include "../rules_common/sim.h"

struct Top : sc_module {
  sc_in<bool> SC_NAMED(clk), SC_NAMED(rst_bar);
  msg_channel<word_t> SC_NAMED(in), SC_NAMED(job), SC_NAMED(ack), SC_NAMED(effect);
  edge_fifo<> q{"q"};
  dut u;
  sc_signal<bool> SC_NAMED(release_second), SC_NAMED(accepted), SC_NAMED(drained), SC_NAMED(future);
  sc_signal<unsigned> SC_NAMED(reader_inventory);
  const bool more, stall;
  bool checked=false;

  SC_HAS_PROCESS(Top);
  Top(sc_module_name name,bool extra,bool blocked,bool wrong=false)
    : sc_module(name),u("u",wrong),more(extra),stall(blocked) {
    q.clk(clk); q.rst_bar(rst_bar); q.put(in); q.get(job);
    u.clk(clk); u.rst_bar(rst_bar); u.job(job); u.ack(ack); u.effect(effect);
#ifndef __SYNTHESIS__
    ack.disable_spawn_in(); effect.disable_spawn_in();
#endif
    SC_THREAD(source); sensitive << clk.pos(); reset_signal_is(rst_bar,false);
    SC_THREAD(monitor); sensitive << clk.pos(); reset_signal_is(rst_bar,false);
  }

  void source() {
    in.reset_push(); wait();
    in.push(11);
    if (more) {
      while (!release_second.read()) wait();
      in.push(12);
    }
  }

  void monitor() {
    ack.rdy=false; effect.rdy=false; release_second=false;
    accepted=false; drained=false; future=false; reader_inventory=0;
    wait();
    ack.rdy=true;
    unsigned inputs=0, transfers=0, pops=0, acks=0, effects=0, first=0;
    bool match=false;
    for (unsigned e=1;e<=19;++e) {
      effect.rdy=!stall && e>=8;
      wait();
      if (e==9) release_second=true;
      check(fire(in)==(e==1 || (more && e==11)),"stimulus edge");
      check(fire(job)==(e==2 || (more && e==12)),"FIFO read edge");
      check(fire(ack)==(e==3 || (more && e==13)),"acknowledgment edge");
      check(fire(effect)==(!stall && (e==8 || (more && e==16))),"deferred transfer");
      inputs+=fire(in); transfers+=fire(job);
      if (fire(ack)) {
        if (acks==0) match=ack.dat.read()==11;    // R selects the first acknowledgment.
        else check(ack.dat.read()==12,"second job identity");
        ++acks;
      }
      if (fire(effect)) {
        check(effect.dat.read()==75+effects,"deferred value");
        ++effects;
      }
      const bool old_active=u.active.read();
      wait(100,SC_PS);
      if (!old_active && u.active.read()) ++pops;
      check(transfers>=pops && pops>=effects,"inventory underflow");
      reader_inventory=transfers-pops;
      const bool more_to_send=inputs<(more ? 2u : 1u);
      const bool empty=!q.used.read() && transfers==pops && !u.active.read();
      const bool only_pop=u.waiting.read() && !ack.vld.read() && !effect.vld.read();
      const bool complete=match && empty && only_pop && !more_to_send;
      accepted=match; drained=complete; future=more_to_send;
      if (complete && !first) first=e;
      check(inputs==q.used.read()+transfers-pops+unsigned(u.active.read())+effects,"work balance");
      check(match==(!u.wrong && e>=3),"acceptance predicate");
      check(complete==(!stall && !u.wrong && e>=(more ? 16u : 8u)),"drain observation");
      if (e==3) check(!q.used.read() && u.active.read() && !complete,"hidden job");
      if (e==8 && more) check(empty && only_pop && more_to_send && !complete,"future input");
    }
    check(first==(u.wrong || stall ? 0u : more ? 16u : 8u),"first complete diagnostic");
    std::cout << name() << " acceptance=" << match << " first drained edge=" << first
              << " effects=" << effects << " active=" << u.active.read() << "\n";
    checked=true;
  }

  void trace(sc_trace_file *tf) {
    const std::string p=std::string(name())+".";
    trace_bus(tf,in,p+"in"); trace_bus(tf,job,p+"job"); trace_bus(tf,ack,p+"ack");
    trace_bus(tf,effect,p+"effect"); sc_trace(tf,q.used,p+"used");
    sc_trace(tf,u.active,p+"active"); sc_trace(tf,u.waiting,p+"waiting");
    sc_trace(tf,u.saved,p+"saved"); sc_trace(tf,reader_inventory,p+"reader_inventory");
    sc_trace(tf,accepted,p+"accepted"); sc_trace(tf,drained,p+"drained"); sc_trace(tf,future,p+"future");
  }
};

int sc_main(int argc,char **argv) {
  simulation sim(argc,argv);
  Top a("single",false,false), b("more",true,false), c("held",false,true), d("wrong",false,false,true);
  sim.bind(a); sim.bind(b); sim.bind(c); sim.bind(d); sim.start(); sc_start(24,SC_NS);
  return sim.result(a.checked && b.checked && c.checked && d.checked);
}
