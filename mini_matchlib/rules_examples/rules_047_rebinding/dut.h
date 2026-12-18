#pragma once
#include "../rules_common/edge_fifo.h"

// One registered network and one physically independent transfer.
struct dut : sc_module {
  sc_in<bool> SC_NAMED(clk), SC_NAMED(rst_bar);
  msg_out<word_t> SC_NAMED(out1);
  sc_signal<word_t> SC_NAMED(a), SC_NAMED(b), SC_NAMED(z), SC_NAMED(sample);
  sc_signal<bool> SC_NAMED(p);

  SC_CTOR(dut) {
    SC_METHOD(sum); sensitive << a << b;
    SC_METHOD(parity); sensitive << z;
    SC_THREAD(registers); sensitive << clk.pos(); reset_signal_is(rst_bar,false);
    SC_THREAD(send); sensitive << clk.pos(); reset_signal_is(rst_bar,false);
  }

  void sum() { z = a.read()+b.read(); }
  void parity() { p = z.read()[0]; }

  void registers() {
    a = 1; b = 2; sample = 0;
    wait(); wait();
    sample = z.read();
    a = 4; b = 5;
    wait();
    sample = z.read();
    a = 6;
    wait();
    sample = z.read();
  }

  void send() {
    out1.reset_push();
    wait();
    out1.push(73);
  }
};
