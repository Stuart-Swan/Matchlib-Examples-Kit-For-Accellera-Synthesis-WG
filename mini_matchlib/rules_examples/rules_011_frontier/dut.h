#pragma once
#include "../rules_common/edge_fifo.h"

// Core.16(1)-(3). Every call targets the same one-entry FIFO.
// The ordinal also appears on the data pins, so a continuously high
// valid can be decoded without access to private port state.
struct dut : sc_module {
  sc_in<bool> SC_NAMED(clk);
  sc_in<bool> SC_NAMED(rst_bar);
  msg_out<word_t> SC_NAMED(out1);
  sc_signal<unsigned> SC_NAMED(prepared);
  sc_signal<unsigned> SC_NAMED(returned);

  SC_CTOR(dut) {
    SC_THREAD(producer);
    sensitive << clk.pos();
    reset_signal_is(rst_bar, false);
  }

  void producer() {
    out1.reset_push();
    prepared = 0;
    returned = 0;
    wait();
    for (unsigned k=1; k<=3; ++k) {
      prepared = k;           // Reached the call, even if its port is busy.
      out1.push(word_t(k));   // Filler, blocked target, then successor.
      returned = k;
    }
  }
};
