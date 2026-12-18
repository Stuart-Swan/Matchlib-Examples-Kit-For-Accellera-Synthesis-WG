#pragma once
#include "../rules_common/edge_fifo.h"

// Guide section 5, "A branch after a Pop". The alternate instance
// implements J.StableRead-Reduction at the original expression site.
struct dut : sc_module {
  sc_in<bool> SC_NAMED(clk);
  sc_in<bool> SC_NAMED(rst_bar);
  sc_in<word_t> SC_NAMED(cfg);
  msg_in<word_t> SC_NAMED(bit_in);
  msg_out<word_t> SC_NAMED(out1);
  sc_signal<bool> SC_NAMED(popped);
  sc_signal<unsigned> SC_NAMED(read_count);
  sc_signal<bool> SC_NAMED(done);
  const bool substitute;

  SC_HAS_PROCESS(dut);
  dut(sc_module_name name, bool reduced) : sc_module(name), substitute(reduced) {
    SC_THREAD(run);
    sensitive << clk.pos();
    reset_signal_is(rst_bar, false);
  }

  word_t read_cfg() {
    read_count = read_count.read()+1;  // Instrument only an executed expression.
    return cfg.read();
  }

  void run() {
    bit_in.reset_pop();
    out1.reset_push();
    popped = false;
    read_count = 0;
    done = false;
    wait();
    wait();                  // Initial unary anchor a.
    const word_t b = bit_in.pop();
    popped = true;
    word_t y = 0;
    if (b) y = substitute ? word_t(7) : read_cfg();
    out1.push(y);
    done = true;
  }
};
