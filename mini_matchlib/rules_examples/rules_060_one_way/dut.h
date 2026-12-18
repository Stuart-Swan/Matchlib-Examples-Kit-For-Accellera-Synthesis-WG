#pragma once
#include "../rules_common/edge_fifo.h"

// Two separate one-way interfaces. Neither exposes a complementary
// handshake pin. accepted and supplied are diagnostic taps only.
struct dut : sc_module {
  sc_in<bool> SC_NAMED(clk), SC_NAMED(rst_bar);
  sc_in<bool> SC_NAMED(vld), SC_NAMED(rdy);
  sc_in<word_t> SC_NAMED(in_data);
  sc_out<word_t> SC_NAMED(out_data);
  sc_signal<bool> SC_NAMED(accepted), SC_NAMED(supplied);
  sc_signal<unsigned> SC_NAMED(sum), SC_NAMED(count);
  const bool miss_input, miss_output;

  SC_HAS_PROCESS(dut);
  dut(sc_module_name name,bool busy,bool empty)
    : sc_module(name),miss_input(busy),miss_output(empty) {
    SC_THREAD(receiver); sensitive << clk.pos(); reset_signal_is(rst_bar,false);
    SC_THREAD(producer); sensitive << clk.pos(); reset_signal_is(rst_bar,false);
  }

  void receiver() {
    accepted = false; sum = 0;
    wait();
    for (unsigned e=1; e<=7; ++e) {
      wait();
      const bool take = vld.read() && !(miss_input && e==2);
      accepted = take;
      if (take) sum = sum.read()+in_data.read().to_uint();
    }
  }

  void producer() {
    // A fixed-rate producer. Each requested slot has a prescribed
    // sample. In the negative trial slot 2 is unavailable and stale
    // bits remain on the wire, numerically equal to the required 9.
    const unsigned stream[] = {9,9,15,21,25};
    count = 0; supplied = false; out_data = 0;
    wait();
    unsigned slot = 0;
    out_data = stream[slot];
    for (unsigned e=1; e<=7; ++e) {
      wait();
      const bool present = !(miss_output && slot==1);
      supplied = rdy.read() && present;
      if (rdy.read()) {
        if (present) count = count.read()+1;
        if (slot<4) ++slot;
        if (!(miss_output && slot==1)) out_data = stream[slot];
      }
    }
  }
};
