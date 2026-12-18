#include "dut.h"
#include "../rules_common/sim.h"

struct Top : sc_module {
  sc_in<bool> SC_NAMED(clk), SC_NAMED(rst_bar);
  msg_channel<word_t> SC_NAMED(prior), SC_NAMED(future);
  sync_channel<> SC_NAMED(sync);
  sc_signal<unsigned> SC_NAMED(bad_marker), SC_NAMED(bad_gate), SC_NAMED(naive);
  dut u;
  const bool traffic;
  const unsigned peer;
  bool checked=false;

  SC_HAS_PROCESS(Top);
  Top(sc_module_name name,decode m,bool leak,bool send,unsigned q=3,unsigned delay=2,unsigned ack=8)
    : sc_module(name),u("u",m,leak,q,delay),traffic(send),peer(ack) {
    u.clk(clk); u.rst_bar(rst_bar); u.prior(prior); u.future(future); u.sync(sync);
#ifndef __SYNTHESIS__
    prior.disable_spawn_in();
#endif
    SC_THREAD(barrier); sensitive << clk.pos(); reset_signal_is(rst_bar,false);
    SC_THREAD(source); sensitive << clk.pos(); reset_signal_is(rst_bar,false);
    SC_THREAD(monitor); sensitive << clk.pos(); reset_signal_is(rst_bar,false);
  }

  void barrier() { sync.reset_push(); wait(); wait(peer-1); sync.sync_write(); }
  void source() { future.reset_push(); wait(); if (traffic) future.push(93); }

  void monitor() {
    prior.rdy=false; bad_marker=0; bad_gate=0; naive=0;
    wait(); prior.rdy=true;
    const unsigned reach=u.before+1, offer=reach+u.prep;
    const unsigned commit=std::max(offer,peer);
    const unsigned accept=u.leak ? reach : commit+1;
    unsigned m=0, g=0, n=0;
    bool prior_done=false, committed=false, received=false;
    for (unsigned e=1;e<=11;++e) {
      wait();
      const bool mark=u.marked.read(), ready=sync.rdy.read(), valid=sync.vld.read();
      check(fire(prior)==(e==u.before),"hidden predecessor timing");
      check(u.prior_reached.read()==(e>=u.before),"prior reach");
      if (fire(prior)) check(prior.dat.read()==49,"predecessor identity");
      // Infer entry from the observed predecessor and this serial controller.
      // No earlier work remains to initiate once its transfer has occurred.
      const bool pending=prior_done && !committed;
      check(u.next_sync.read()==pending,"owner control path");
      if (mark && !u.prior_reached.read() && !m) m=e;
      if (pending && !mark && !m) m=e;
      if (pending && future.rdy.read() && !g) g=e;
      if (mark && future.rdy.read() && !n) n=e;  // Unsafe shortcut for comparison.
      bad_marker=m; bad_gate=g; naive=n;
      const unsigned first=u.marker==early ? 2 : u.marker==on_offer ? offer : reach;
      check(mark==(e>=first && e<=commit),"marker decode");
      check(ready==(e>=offer && e<=commit) && valid==(e>=peer && e<=commit),"barrier offers");
      check((ready && valid)==(e==commit),"barrier completion");
      check(future.vld.read()==(traffic && e<=accept),"future offer lifetime");
      check(fire(future)==(traffic && e==accept),"future transfer");
      prior_done|=fire(prior); committed|=ready && valid; received|=fire(future);
      wait(100,SC_PS);
      check(u.closed.read()==committed && u.full.read()==received,"closing and occupancy");
      if (received) check(u.slot.read()==93,"new interval data");
    }
    check(m==(u.marker==early ? 2u : u.marker==on_offer ? reach : 0u),"reach bounds");
    check(g==(u.leak ? reach : 0u),"availability from actual reach");
    check(n==((u.leak && u.marker!=on_offer) ? reach : 0u),"marker-only monitor");
    check(committed==(commit<=11) && received==(traffic && accept<=11),"prefix classification");
    std::cout << name() << " reach=" << reach << " first offer=" << (offer<=11 ? offer : 0)
              << " commit=" << (committed ? commit : 0) << " marker error=" << m
              << " gate error=" << g << " marker-only gate error=" << n << "\n";
    checked=true;
  }

  void trace(sc_trace_file *tf) {
    const std::string p=std::string(name())+".";
    trace_bus(tf,prior,p+"prior"); trace_bus(tf,future,p+"future");
    sc_trace(tf,sync.rdy,p+"ready"); sc_trace(tf,sync.vld,p+"valid");
    sc_trace(tf,u.prior_reached,p+"prior_reached"); sc_trace(tf,u.next_sync,p+"next_sync");
    sc_trace(tf,u.marked,p+"marked"); sc_trace(tf,u.closed,p+"closed");
    sc_trace(tf,u.full,p+"full"); sc_trace(tf,u.slot,p+"slot");
    sc_trace(tf,bad_marker,p+"bad_marker"); sc_trace(tf,bad_gate,p+"bad_gate");
    sc_trace(tf,naive,p+"naive");
  }
};

int sc_main(int argc,char **argv) {
  simulation sim(argc,argv);
  Top a("exact",on_entry,false,true), b("early",early,false,false),
      c("late",on_offer,false,false), d("idle",on_offer,true,false),
      e("active",on_offer,true,true), f("open",on_offer,true,false,3,10,16),
      g("delayed",on_entry,false,true,5,2,9), h("gate",on_entry,true,false);
  Top *trials[]={&a,&b,&c,&d,&e,&f,&g,&h};
  for (Top *t:trials) sim.bind(*t);
  sim.start(); sc_start(13,SC_NS);
  bool complete=true;
  for (Top *t:trials) complete=complete && t->checked;
  return sim.result(complete);
}
