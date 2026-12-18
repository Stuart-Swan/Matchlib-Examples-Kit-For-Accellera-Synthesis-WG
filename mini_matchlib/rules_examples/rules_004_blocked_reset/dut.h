#pragma once
#include "../rules_common/edge_fifo.h"

// Appendix J, J.BlockedPipelineReset. P has a single local word between
// its two blocking calls. The two FIFOs are separate modules in Top.
struct dut : sc_module {
  sc_in<bool> SC_NAMED(clk);
  sc_in<bool> SC_NAMED(rst_bar);
  msg_in<word_t> SC_NAMED(in1);
  msg_out<word_t> SC_NAMED(out1);

  // Observation only. These signals report local state after each edge.
  sc_signal<bool> SC_NAMED(holding);
  sc_signal<word_t> SC_NAMED(held);
  sc_signal<unsigned> SC_NAMED(push_returns);

  SC_CTOR(dut) {
    SC_THREAD(main);
    sensitive << clk.pos();
    reset_signal_is(rst_bar, false);   // sampled reset, including a stalled call
  }

  void main() {
    in1.reset_pop();
    out1.reset_push();
    holding = false;
    held = 0;
    push_returns = 0;
    wait();
    while (true) {
      const word_t w = in1.pop();
      held = w;
      holding = true;
      out1.push(w);
      holding = false;
      push_returns = push_returns.read() + 1;
    }
  }
};
