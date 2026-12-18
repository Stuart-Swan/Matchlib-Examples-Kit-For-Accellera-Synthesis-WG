#pragma once
#include "../rules_common/edge_fifo.h"

// J.R2CEdgeSample. C reads the register outputs. Both registers update
// after the consumer has sampled this edge's settled combinational sum.
struct dut : sc_module {
  sc_in<bool> SC_NAMED(clk);
  sc_in<bool> SC_NAMED(rst_bar);
  msg_out<word_t> SC_NAMED(out1);
  sc_signal<word_t> SC_NAMED(a_q);
  sc_signal<word_t> SC_NAMED(b_q);
  sc_signal<word_t> SC_NAMED(z);
  sc_signal<bool> SC_NAMED(p);
  sc_signal<word_t> SC_NAMED(saved);

  SC_CTOR(dut) {
    SC_THREAD(producer);
    sensitive << clk.pos();
    reset_signal_is(rst_bar, false);
    SC_METHOD(sum);
    sensitive << a_q << b_q;
    SC_METHOD(parity);
    sensitive << z;
    SC_THREAD(consumer);
    sensitive << clk.pos();
    reset_signal_is(rst_bar, false);
  }

  void producer() {
    a_q = 1;
    b_q = 2;
    wait();
    wait();             // Edge 1. These writes create the NEXT snapshot.
    a_q = 4;
    b_q = 5;
    wait(3);            // After edge 4, also exercise 8-bit overflow.
    a_q = 250;
    b_q = 9;
  }

  void sum() { z = word_t(a_q.read() + b_q.read()); }
  void parity() { p = z.read()[0]; }

  void consumer() {
    out1.reset_push();
    saved = 0;
    wait();
    wait();
    const word_t sample = z.read();
    saved = sample;
    wait(2);
    out1.push(sample);
  }
};
