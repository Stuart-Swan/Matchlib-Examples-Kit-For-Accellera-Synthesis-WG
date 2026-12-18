#pragma once
#include "../rules_common/edge_fifo.h"

enum schedule { ordinary, serial, eager, wrong_value };

// One process, distinct endpoints, two independent words. The ordinary
// version uses the library calls. The other schedules expose the pins.
struct dut : sc_module {
  sc_in<bool> SC_NAMED(clk), SC_NAMED(rst_bar);
  msg_out<word_t> SC_NAMED(a), SC_NAMED(b);
  const schedule mode;

  SC_HAS_PROCESS(dut);
  dut(sc_module_name name,schedule m) : sc_module(name),mode(m) {
    if (mode==ordinary) {
      SC_THREAD(calls); sensitive << clk.pos(); reset_signal_is(rst_bar,false);
    } else {
#ifndef __SYNTHESIS__
      a.enable_port_access(); b.enable_port_access();
#endif
      SC_THREAD(pins); sensitive << clk.pos(); reset_signal_is(rst_bar,false);
    }
  }
  void calls() {
    a.reset_push(); b.reset_push(); wait();
    a.push(17);
    b.push(42);
  }
  void pins() {
    a.vld=false; b.vld=false; a.dat=0; b.dat=0; wait();
    a.dat=17; b.dat=mode==wrong_value ? 43 : 42;
    a.vld=true; b.vld=mode!=serial;
    while (true) {
      wait();
      if (a.vld.read() && a.rdy.read()) {
        a.vld=false;
        if (mode==serial) b.vld=true;
      }
      if (b.vld.read() && b.rdy.read()) b.vld=false;
    }
  }
};
