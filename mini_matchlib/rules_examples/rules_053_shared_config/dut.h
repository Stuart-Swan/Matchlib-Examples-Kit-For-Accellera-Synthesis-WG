#pragma once
#include "../rules_common/edge_fifo.h"

// Each instance owns its own initial wait. The direct pin is shared.
// Only an enabled evaluation fetches the operand into the result register.
struct reader : sc_module {
  sc_in<bool> SC_NAMED(clk), SC_NAMED(rst_bar), SC_NAMED(clear), SC_NAMED(use);
  sc_in<word_t> SC_NAMED(cfg);
  sc_signal<bool> SC_NAMED(start), SC_NAMED(anchor), SC_NAMED(evaluated);
  sc_signal<word_t> SC_NAMED(value);

  SC_CTOR(reader) {
    SC_THREAD(run); sensitive << clk.pos(); reset_signal_is(rst_bar,false);
  }

  void run() {
    start = false; anchor = false; evaluated = false; value = 0;
    wait();
    bool restart = false, initial = true;
    while (true) {
      wait();
      start = false; anchor = false; evaluated = false;
      if (clear.read()) {
        restart = true; initial = true; value = 0;
      } else if (restart) {
        start = true; restart = false;
      } else if (initial) {
        anchor = true; initial = false;
      } else if (use.read()) {
        value = cfg.read(); evaluated = true;
      }
    }
  }
};
