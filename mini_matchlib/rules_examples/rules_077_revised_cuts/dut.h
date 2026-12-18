#pragma once
#include "../rules_common/edge_fifo.h"

// Independent processes and endpoints. No inter-channel order is
// imposed by the observation. Each endpoint sends one fixed occurrence.
struct dut : sc_module {
  sc_in<bool> SC_NAMED(clk), SC_NAMED(rst_bar);
  msg_out<word_t> SC_NAMED(x), SC_NAMED(y), SC_NAMED(z);
  const bool source, corrupt;

  SC_HAS_PROCESS(dut);
  dut(sc_module_name name,bool ref,bool bad)
    : sc_module(name),source(ref),corrupt(bad) {
    SC_THREAD(send_x); sensitive << clk.pos(); reset_signal_is(rst_bar,false);
    SC_THREAD(send_y); sensitive << clk.pos(); reset_signal_is(rst_bar,false);
    SC_THREAD(send_z); sensitive << clk.pos(); reset_signal_is(rst_bar,false);
  }

  void send_x() { x.reset_push(); wait(); wait(source ? 79 : 19); x.push(17); }
  void send_y() { y.reset_push(); wait(); wait(source ? 19 : 79); y.push(corrupt ? 99 : 23); }
  void send_z() { z.reset_push(); wait(); wait(source ? 124 : 109); z.push(29); }
};
