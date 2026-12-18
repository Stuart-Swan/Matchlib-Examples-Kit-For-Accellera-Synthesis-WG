#pragma once
#include "../rules_common/edge_fifo.h"

// A stateful sampler consumes every other settled sum. It has no inputs
// from proof instrumentation. The reported checksum uses only real samples.
struct dut : sc_module {
  sc_in<bool> SC_NAMED(clk), SC_NAMED(rst_bar);
  msg_out<word_t> SC_NAMED(report);
  sc_signal<word_t> SC_NAMED(q), SC_NAMED(z), SC_NAMED(parity_input);
  sc_signal<bool> SC_NAMED(p), SC_NAMED(take);
  sc_signal<unsigned> SC_NAMED(samples), SC_NAMED(total);

  SC_CTOR(dut) {
    SC_METHOD(sum); sensitive << q;
    SC_METHOD(parity); sensitive << z;
    SC_THREAD(drive); sensitive << clk.pos(); reset_signal_is(rst_bar,false);
    SC_THREAD(sampler); sensitive << clk.pos(); reset_signal_is(rst_bar,false);
  }

  void drive() {
    q = 2;
    wait(); wait();
    q = 8;
    wait(2);
    q = 9;
    wait(2);
    q = 11;
  }

  void sum() { z = q.read()+1; }
  void parity() {
    parity_input = z.read();  // Instrumentation. Last input evaluated by this method.
    p = z.read()[0];
  }

  void sampler() {
    report.reset_push();
    take = false; samples = 0; total = 0;
    wait(); wait();
    unsigned n = 0, s = 0;
    for (unsigned i=1; i<=6; ++i) {
      if (take.read()) {
        s += z.read().to_uint();
        samples = ++n;
        total = s;
      }
      take = !take.read();
      if (i<6) wait();
    }
    report.push(word_t(s));
  }
};
