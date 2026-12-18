#pragma once
#include "../rules_common/edge_fifo.h"

// Appendix L, "An interrupt controller samples two requests".
// The arbiter sees two level requests. Its one-hot grant acknowledges
// the selected interrupt at the service edge.
struct dut : sc_module {
  sc_in<bool> SC_NAMED(clk), SC_NAMED(rst_bar);
  sc_in<bool> SC_NAMED(service), SC_NAMED(irq_a), SC_NAMED(irq_b);
  sc_out<unsigned> SC_NAMED(grant);
  sc_signal<unsigned> SC_NAMED(sampled), SC_NAMED(winner);

  SC_CTOR(dut) {
    SC_METHOD(priority);
    sensitive << service << irq_a << irq_b;
    SC_THREAD(record);
    sensitive << clk.pos();
    reset_signal_is(rst_bar,false);
  }

  void priority() {
    grant = !service ? 0 : irq_a ? 1 : irq_b ? 2 : 0;
  }

  void record() {
    sampled = 0;
    winner = 0;
    wait();
    while (true) {
      if (service) {
        sampled = unsigned(irq_a) + 2*unsigned(irq_b);
        winner = grant.read();
      }
      wait();
    }
  }
};
