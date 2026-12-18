#pragma once
#include "../rules_common/staging.h"

// Guide section 5, independent pair, identity representations.
// One result register U. Its reservation starts before either Pop returns.
struct dut : sc_module {
  sc_in<bool> SC_NAMED(clk);
  sc_in<bool> SC_NAMED(rst_bar);
  msg_in<word_t> SC_NAMED(a);
  msg_in<word_t> SC_NAMED(b);
  msg_out<word_t> SC_NAMED(out1);
  sc_signal<bool> SC_NAMED(reserved);
  sc_signal<bool> SC_NAMED(full);
  sc_signal<word_t> SC_NAMED(u);

  SC_CTOR(dut) {
#ifndef __SYNTHESIS__
    a.enable_port_access(); b.enable_port_access(); out1.enable_port_access();
#endif
    SC_METHOD(drive);
    sensitive << reserved << a.vld << b.vld << full << u;
    SC_THREAD(run);
    sensitive << clk.pos();
    reset_signal_is(rst_bar,false);
  }

  static word_t combine(word_t x, word_t y) { return word_t(x+y); }

  void drive() {
    a.rdy = reserved && b.vld;
    b.rdy = reserved && a.vld;
    out1.vld = full.read();
    out1.dat = u.read();
  }

  void run() {
    reserved = false; full = false; u = 0;
    wait();
    for (int j=0; j<4; ++j) {
      reserved = true;
      do { wait(); } while (!(a.rdy && a.vld && b.rdy && b.vld));
      reserved = false;
      u = combine(a.dat.read(),b.dat.read());
      full = true;
      // Offer the dependent Push in the next cycle. Keep U until commit.
      do { wait(); } while (!(out1.vld && out1.rdy));
      full = false;
    }
  }
};
