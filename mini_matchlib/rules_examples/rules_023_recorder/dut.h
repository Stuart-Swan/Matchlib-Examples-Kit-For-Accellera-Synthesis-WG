#pragma once
#include "../rules_common/edge_fifo.h"

// A free-running stream. The receiver and producer have no recorder ports.
struct dut : sc_module {
  sc_in<bool> SC_NAMED(clk), SC_NAMED(rst_bar);
  msg_out<word_t> SC_NAMED(out1);

  SC_CTOR(dut) {
    SC_THREAD(run);
    sensitive << clk.pos();
    reset_signal_is(rst_bar,false);
  }

  void run() {
    out1.reset_push();
    wait();
    for (unsigned j=0; j<8; ++j) out1.push(0x40+(j%4));
  }
};
