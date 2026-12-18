#pragma once
#include "../rules_common/edge_fifo.h"

// The local reset is a synchronous input to A. The global testbench
// reset is used only for startup. B keeps clocking during A's hold.
struct dut : sc_module {
  sc_in<bool> SC_NAMED(clk), SC_NAMED(rst_bar), SC_NAMED(reset_a);
  msg_out<word_t> SC_NAMED(report);
  sc_signal<word_t> SC_NAMED(qa), SC_NAMED(qb), SC_NAMED(a), SC_NAMED(b);
  sc_signal<bool> SC_NAMED(held), SC_NAMED(enter);
  sc_signal<unsigned> SC_NAMED(ticks);

  SC_CTOR(dut) {
    SC_METHOD(network_a); sensitive << qa;
    SC_METHOD(network_b); sensitive << qb;
    SC_METHOD(boundary); sensitive << reset_a << held;
    SC_THREAD(island_a); sensitive << clk.pos(); reset_signal_is(rst_bar,false);
    SC_THREAD(island_b); sensitive << clk.pos(); reset_signal_is(rst_bar,false);
  }

  void network_a() { a = qa.read()+1; }
  void network_b() { b = qb.read()+1; }
  void boundary() { enter = reset_a.read() && !held.read(); }

  void island_a() {
    qa = 0; held = false;
    wait(); wait();
    while (true) {
      held = reset_a.read();
      if (reset_a) qa = 4;
      else if (qa.read()==0) qa = 4;
      wait();
    }
  }

  void island_b() {
    qb = 2; ticks = 0; report.reset_push();
    wait(); wait();
    unsigned sum = 0;
    for (unsigned i=1; i<=5; ++i) {
      sum += b.read().to_uint();
      ticks = i;
      if (i==1) qb = 8;
      if (i==4) qb = 10;
      if (i<5) wait();
    }
    report.push(word_t(sum));
  }
};
