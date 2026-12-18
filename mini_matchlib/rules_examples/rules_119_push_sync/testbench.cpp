#include "dut.h"
#include "../rules_common/sim.h"
#include <memory>

struct Top : sc_module {
  sc_in<bool> SC_NAMED(clk), SC_NAMED(rst_bar);
  msg_channel<word_t> SC_NAMED(front), SC_NAMED(tail), SC_NAMED(next);
  sync_channel<> SC_NAMED(barrier);
  std::unique_ptr<edge_fifo<1>> buffer;
  sc_signal<bool> SC_NAMED(offer_risk), SC_NAMED(early_sync), SC_NAMED(before_delivery);
  dut u;
  const unsigned consume, peer;
  bool checked=false;

  SC_HAS_PROCESS(Top);
  Top(sc_module_name name,unsigned sink,unsigned partner,bool staged=false,bool pins=false)
    : sc_module(name),u("u",pins),consume(sink),peer(partner) {
    u.clk(clk); u.rst_bar(rst_bar); u.send(front); u.barrier(barrier); u.next(next);
    if (staged) {
      buffer.reset(new edge_fifo<1>("q"));
      buffer->clk(clk); buffer->rst_bar(rst_bar); buffer->put(front); buffer->get(tail);
    }
#ifndef __SYNTHESIS__
    if (!staged) { front.disable_spawn_in(); tail.disable_spawn_out(); }
    tail.disable_spawn_in(); next.disable_spawn_in();
#endif
    SC_THREAD(partner_thread); sensitive << clk.pos(); reset_signal_is(rst_bar,false);
    SC_THREAD(monitor); sensitive << clk.pos(); reset_signal_is(rst_bar,false);
  }

  void partner_thread() {
    barrier.reset_push(); wait();
    if (peer>1) wait(peer-1);
    barrier.sync_write();
  }

  void monitor() {
    msg_channel<word_t>& wire=buffer ? tail : front;
    wire.rdy=false; next.rdy=false; offer_risk=false; early_sync=false; before_delivery=false;
    wait();
    const unsigned admit=buffer ? 1 : consume;
#ifdef __SYNTHESIS__
    const unsigned ret=admit;
#else
    const unsigned ret=u.pins ? admit : 0;
#endif
    const unsigned offer=ret+1, sync=std::max(peer,offer);
    unsigned accepted=0, received=0, closed=0;
    check(!fire(front) && !fire(next),"premature transfer");
    for (unsigned e=1;e<=12;++e) {
      wire.rdy=e>=consume; next.rdy=true;
      wait();
      check(u.returned.read()==(e>ret),"blocking return edge");
      check(front.vld.read()==(e<=admit) && fire(front)==(e==admit),"front handshake");
      if (front.vld.read()) check(front.dat.read()==49,"held Push byte");
      if (fire(front)) ++accepted;
      if (fire(wire)) { ++received; check(wire.dat.read()==49,"receiver value"); }
      check(fire(wire)==(e==consume),"delivery schedule");
      const bool ready=barrier.rdy.read(), valid=barrier.vld.read();
      check(ready==(e>=offer && e<=sync) && valid==(e>=peer && e<=sync),"paired offer lifetime");
      // This candidate binding dates Commit at front. Treat any peer
      // arrival from edge 1 as permitted. Count same-edge admission first.
      if (ready && !accepted) offer_risk=true;
      if (ready && valid) {
        ++closed;
        early_sync=!accepted;
        before_delivery=!received;
      }
      check(fire(next)==(e==sync+1),"following interval edge");
      if (fire(next)) check(next.dat.read()==82 && closed==1,"following call");
      wait(100,SC_PS);
      check(u.closed.read()==(e>=sync),"sync return");
      if (buffer) check(buffer->used.read()==accepted-received,"resident word across sync");
    }
    check(accepted==1 && received==1 && closed==1,"multiplicity");
    check(offer_risk.read()==(offer<admit) && early_sync.read()==(sync<admit),"front fence");
    check(before_delivery.read()==(sync<consume),"delivery order");
    std::cout << name() << " return=" << ret << " admission=" << admit << " sync=" << sync
              << " delivery=" << consume << " early offer=" << offer_risk.read()
              << " early sync=" << early_sync.read() << "\n";
    checked=true;
  }

  void trace(sc_trace_file *tf) {
    const std::string p=std::string(name())+".";
    trace_bus(tf,front,p+"front"); trace_bus(tf,next,p+"next");
    if (buffer) { trace_bus(tf,tail,p+"tail"); sc_trace(tf,buffer->used,p+"used"); }
    sc_trace(tf,u.returned,p+"returned"); sc_trace(tf,u.closed,p+"closed");
    sc_trace(tf,barrier.rdy,p+"ready"); sc_trace(tf,barrier.vld,p+"valid");
    sc_trace(tf,offer_risk,p+"offer_risk"); sc_trace(tf,early_sync,p+"early_sync");
    sc_trace(tf,before_delivery,p+"before_delivery");
  }
};

int sc_main(int argc,char **argv) {
  simulation sim(argc,argv);
  Top a("immediate",1,1), b("slow",6,1), c("late_peer",6,8),
      d("buffered",6,1,true), e("physical",6,1,false,true);
  sim.bind(a); sim.bind(b); sim.bind(c); sim.bind(d); sim.bind(e);
  sim.start(); sc_start(17,SC_NS);
  return sim.result(a.checked && b.checked && c.checked && d.checked && e.checked);
}
