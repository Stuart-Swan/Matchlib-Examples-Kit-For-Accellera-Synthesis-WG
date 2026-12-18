#pragma once
#include "../rules_common/edge_fifo.h"

// All trials claim the same positive, one-entry, old-state FIFO law.
// Three deliberately faulty realizations separate TL2 from TL3.
enum variant { normal, fall_through, replace_full, veto_pop };

struct dut : sc_module {
  sc_in<bool> SC_NAMED(clk), SC_NAMED(rst_bar);
  msg_in<word_t> SC_NAMED(put);
  msg_out<word_t> SC_NAMED(get);
  sc_signal<bool> SC_NAMED(full), SC_NAMED(pushed), SC_NAMED(popped);
  sc_signal<word_t> SC_NAMED(head);
  const variant mode;

  SC_HAS_PROCESS(dut);
  dut(sc_module_name name,variant v) : sc_module(name),mode(v) {
#ifndef __SYNTHESIS__
    put.enable_port_access(); get.enable_port_access();
#endif
    SC_METHOD(pins); sensitive << rst_bar << full << head << put.vld << put.dat << get.rdy;
    SC_THREAD(store); sensitive << clk.pos(); reset_signal_is(rst_bar,false);
  }

  void pins() {
    const bool forward = mode==fall_through && !full.read() && put.vld.read();
    put.rdy = rst_bar.read() && (!full.read() || (mode==replace_full && get.rdy.read()));
    get.vld = rst_bar.read() && (full.read() || forward);
    get.dat = forward ? put.dat.read() : head.read();
  }

  void store() {
    full = false; head = 0; pushed = false; popped = false;
    wait();
    while (true) {
      const bool p = put.vld.read() && put.rdy.read();
      const bool d = get.vld.read() && get.rdy.read() && mode!=veto_pop;
      pushed = p; popped = d;
      if (p) head = put.dat.read();
      // The two illegal simultaneous actions leave occupancy unchanged.
      if (p!=d) full = p;
      wait();
    }
  }
};
