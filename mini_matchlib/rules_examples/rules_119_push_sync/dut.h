#pragma once
#include "../rules_common/edge_fifo.h"

// The native path is a blocking Push immediately followed by a paired
// sync. The pin control explicitly waits for physical admission.
struct dut : sc_module {
  sc_in<bool> SC_NAMED(clk), SC_NAMED(rst_bar);
  msg_out<word_t> SC_NAMED(send), SC_NAMED(next);
  sync_in<> SC_NAMED(barrier);
  sc_signal<bool> SC_NAMED(returned), SC_NAMED(closed);
  const bool pins;

  SC_HAS_PROCESS(dut);
  dut(sc_module_name name,bool physical) : sc_module(name),pins(physical) {
#ifndef __SYNTHESIS__
    if (pins) send.enable_port_access();
#endif
    SC_THREAD(owner); sensitive << clk.pos(); reset_signal_is(rst_bar,false);
  }

  void owner() {
    if (pins) { send.vld=false; send.dat=0; }
    else send.reset_push();
    barrier.reset_pop(); next.reset_push(); returned=false; closed=false;
    wait();
    if (pins) {
      send.dat=49; send.vld=true;
      do { wait(); } while (!send.rdy.read());
      send.vld=false;
    } else send.push(49);
    returned=true;
    barrier.sync();
    closed=true;
    next.push(82);
  }
};
