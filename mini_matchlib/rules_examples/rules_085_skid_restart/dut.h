#pragma once
#include "../rules_common/edge_fifo.h"

// No pin bypass on this reader. The library supplies its normal input
// behavior, including any prefetch that precedes the call to pop().
struct dut : sc_module {
  sc_in<bool> SC_NAMED(clk), SC_NAMED(rst_bar);
  msg_in<word_t> SC_NAMED(in1);
  msg_out<word_t> SC_NAMED(out);
  sc_signal<bool> SC_NAMED(called), SC_NAMED(done);
  sc_signal<word_t> SC_NAMED(value);

  SC_CTOR(dut) {
    SC_THREAD(run); sensitive << clk.pos(); reset_signal_is(rst_bar,false);
  }
  void run() {
    in1.reset_pop(); out.reset_push();
    called = false; done = false; value = 0;
    wait();
    wait(4);
    called = true;
    const word_t v = in1.pop();
    value = v; done = true;
    out.push(v);
    while (true) wait();
  }
};
