#pragma once
#include "../rules_common/edge_fifo.h"

// Appendix L, two independent outputs. Each writer owns only its own
// port. No shared arbiter, fence, control, or payload dependency.
struct dut : sc_module {
  sc_in<bool> SC_NAMED(clk), SC_NAMED(rst_bar);
  msg_out<word_t> SC_NAMED(x), SC_NAMED(y);
  const int tx, ty;
  const word_t x_value;
  sc_signal<word_t> SC_NAMED(reg), SC_NAMED(z);

  SC_HAS_PROCESS(dut);
  dut(sc_module_name name,bool x_first,word_t payload)
      : sc_module(name), tx(x_first ? 2 : 4), ty(x_first ? 4 : 2), x_value(payload) {
    SC_THREAD(send_x); sensitive << clk.pos(); reset_signal_is(rst_bar,false);
    SC_THREAD(send_y); sensitive << clk.pos(); reset_signal_is(rst_bar,false);
    SC_THREAD(update); sensitive << clk.pos(); reset_signal_is(rst_bar,false);
    SC_METHOD(C); sensitive << reg;
  }

  void send_x() { x.reset_push(); wait(); wait(tx-1); x.push(x_value); }
  void send_y() { y.reset_push(); wait(); wait(ty-1); y.push(23); }

  // Independent register and combinational component for the guide's
  // second observation. An ordinary value-change observer samples z.
  void update() { reg = 4; wait(); wait(2); reg = 6; }
  void C() { z = word_t(reg.read()+1); }
};
