#pragma once
#include "../rules_common/edge_fifo.h"

enum behavior { hold, withdraw, change_byte, change_owner };

// The request at this boundary has no intervening grant or storage.
// Three controls perturb the outstanding request for one stalled cycle.
struct dut : sc_module {
  sc_in<bool> SC_NAMED(clk), SC_NAMED(rst_bar), SC_NAMED(disturb);
  sc_in<unsigned> SC_NAMED(epoch);
  msg_out<word_t> SC_NAMED(tx);
  sc_signal<bool> SC_NAMED(live), SC_NAMED(done);
  sc_signal<unsigned> SC_NAMED(owner);
  const behavior mode;

  SC_HAS_PROCESS(dut);
  dut(sc_module_name name,behavior b) : sc_module(name),mode(b) {
#ifndef __SYNTHESIS__
    tx.enable_port_access();
#endif
    SC_THREAD(send); sensitive << clk.pos(); reset_signal_is(rst_bar,false);
    SC_METHOD(drive); sensitive << live << epoch << disturb;
  }

  void send() {
    live = false; done = false; wait();
    live = true;
    do { wait(); } while (!(tx.vld.read() && tx.rdy.read()));
    live = false; done = true;
    while (true) wait();
  }

  void drive() {
    const bool offer = live.read() && !(disturb.read() && mode==withdraw);
    tx.vld = offer;
    tx.dat = !offer ? 0 : disturb.read() && mode==change_byte ? 43 : 42;
    owner = !offer ? 0 : disturb.read() && mode==change_owner ? 9 : epoch.read();
  }
};
