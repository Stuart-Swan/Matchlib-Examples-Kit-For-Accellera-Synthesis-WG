#pragma once
#include "../rules_common/edge_fifo.h"

enum schedule { ordered, reversed, batch };

// Reach two independent reads in source order A then B. The controller
// below explicitly realizes alternative Issue schedules for that pair.
struct dut : sc_module {
  sc_in<bool> SC_NAMED(clk), SC_NAMED(rst_bar);
  msg_in<word_t> SC_NAMED(a), SC_NAMED(b);
  sc_signal<word_t> SC_NAMED(x), SC_NAMED(y);
  sc_signal<unsigned> SC_NAMED(decided);
  const schedule how;

  SC_HAS_PROCESS(dut);
  dut(sc_module_name name,schedule s) : sc_module(name),how(s) {
#ifndef __SYNTHESIS__
    a.enable_port_access(); b.enable_port_access();
#endif
    SC_THREAD(run); sensitive << clk.pos(); reset_signal_is(rst_bar,false);
  }

  void run() {
    a.rdy = false; b.rdy = false; x = 0; y = 0; decided = 0;
    wait(); wait(3);
    if (how==ordered) {
      a.rdy = true;
      wait(SC_ZERO_TIME);           // A real, separately observed update.
      b.rdy = true;
    } else {
      b.rdy = true;
      if (how==reversed) wait(SC_ZERO_TIME);
      a.rdy = true;                 // In batch both signals update together.
    }
    wait();                         // Common decision edge 4
    if (a.vld.read()) x = a.dat.read();
    if (b.vld.read()) y = b.dat.read();
    decided = unsigned(a.vld.read()) + 2*unsigned(b.vld.read());
    a.rdy = false; b.rdy = false;
  }
};
