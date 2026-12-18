#pragma once
#include "../rules_common/edge_fifo.h"
using pair_t = sc_uint<16>;

// One isolated atomic Pop site with no split capture. Two external
// permission bits feed ONE guard. They grant no separate read rights.
struct dut : sc_module {
  sc_in<bool> SC_NAMED(clk), SC_NAMED(rst_bar), SC_NAMED(launch);
  sc_in<bool> SC_NAMED(left), SC_NAMED(right);
  msg_in<word_t> SC_NAMED(a), SC_NAMED(b);
  msg_out<pair_t> SC_NAMED(out);
  sc_signal<bool> SC_NAMED(pending), SC_NAMED(guard);

  SC_CTOR(dut) {
#ifndef __SYNTHESIS__
    a.enable_port_access(); b.enable_port_access(); out.enable_port_access();
#endif
    SC_METHOD(select); sensitive << pending << left << right << a.vld << b.vld;
    SC_THREAD(run); sensitive << clk.pos(); reset_signal_is(rst_bar,false);
  }

  void select() {
    const bool g = left.read() && right.read();
    guard = g;
    a.rdy = pending.read() && g && b.vld.read();
    b.rdy = pending.read() && g && a.vld.read();
  }

  void run() {
    pending = false; out.vld = false; out.dat = 0;
    wait();
    while (true) {
      if (out.vld.read() && out.rdy.read()) out.vld = false;
      if (launch.read()) pending = true;
      if (a.vld.read() && a.rdy.read() && b.vld.read() && b.rdy.read()) {
        pair_t pair;
        pair.range(15,8) = a.dat.read(); pair.range(7,0) = b.dat.read();
        out.dat = pair; out.vld = true;
        pending = false;
      }
      wait();
    }
  }
};
