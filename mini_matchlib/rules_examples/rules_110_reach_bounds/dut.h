#pragma once
#include "../rules_common/edge_fifo.h"

// A controller model for Core.16. The prior Push is omitted from the
// outer history but remains a real operation on this owner's path.
enum decode { on_entry, early, on_offer };

struct dut : sc_module {
  sc_in<bool> SC_NAMED(clk), SC_NAMED(rst_bar);
  msg_out<word_t> SC_NAMED(prior);
  sync_in<> SC_NAMED(sync);
  msg_in<word_t> SC_NAMED(future);
  sc_signal<bool> SC_NAMED(prior_reached), SC_NAMED(next_sync), SC_NAMED(marked);
  sc_signal<bool> SC_NAMED(preparing), SC_NAMED(closed), SC_NAMED(full);
  sc_signal<word_t> SC_NAMED(slot);
  const decode marker;
  const bool leak;
  const unsigned before, prep;

  SC_HAS_PROCESS(dut);
  dut(sc_module_name name,decode m,bool faulty,unsigned start,unsigned delay)
    : sc_module(name),marker(m),leak(faulty),before(start),prep(delay) {
#ifndef __SYNTHESIS__
    prior.enable_port_access(); future.enable_port_access();
#endif
    SC_THREAD(owner); sensitive << clk.pos(); reset_signal_is(rst_bar,false);
    SC_THREAD(store); sensitive << clk.pos(); reset_signal_is(rst_bar,false);
    SC_METHOD(route); sensitive << rst_bar << preparing << next_sync << sync.rdy << full << closed;
  }

  void owner() {
    sync.reset_pop(); prior.vld=false; prior.dat=0;
    prior_reached=false; preparing=false; next_sync=false; closed=false;
    wait();
    wait();
    preparing=true;                        // Further earlier work still to initiate.
    wait(before-2);
    prior_reached=true; prior.dat=49; prior.vld=true;
    do { wait(); } while (!prior.rdy.read());
    prior.vld=false; preparing=false;
    next_sync=true;                        // The next operation is now the barrier.
    wait(prep);
    sync.sync();
    closed=true; next_sync=false;
  }

  void route() {
    const bool pending=next_sync.read();
    if (marker==early) marked=preparing.read() || pending;
    else if (marker==on_offer) marked=sync.rdy.read();
    else marked=pending;
    // This bank is dedicated to the next interval. The faulty version
    // advertises it during preparation until the first physical offer.
    const bool exposed=leak && pending && !sync.rdy.read();
    future.rdy=rst_bar.read() && !full.read() && (closed.read() || exposed);
  }

  void store() {
    full=false; slot=0; wait();
    while (true) {
      if (future.vld.read() && future.rdy.read()) {
        full=true; slot=future.dat.read();
      }
      wait();
    }
  }
};
