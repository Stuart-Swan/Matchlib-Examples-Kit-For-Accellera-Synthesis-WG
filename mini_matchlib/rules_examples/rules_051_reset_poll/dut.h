#pragma once
#include "../rules_common/edge_fifo.h"

// The reset island includes both ends of this zero-capacity link.
// pending identifies the call before edge priority is applied. The
// decision outputs are one-edge observation taps outside the clear.
struct dut : sc_module {
  sc_in<bool> SC_NAMED(clk), SC_NAMED(rst_bar), SC_NAMED(local_reset);
  msg_in<word_t> SC_NAMED(in1);
  sc_signal<unsigned> SC_NAMED(pending), SC_NAMED(retired);
  sc_signal<bool> SC_NAMED(success), SC_NAMED(start);
  sc_signal<word_t> SC_NAMED(sample);
  const bool decision_first;

  SC_HAS_PROCESS(dut);
  dut(sc_module_name name,bool eligible) : sc_module(name), decision_first(eligible) {
#ifndef __SYNTHESIS__
    in1.enable_port_access();
#endif
    SC_METHOD(request); sensitive << pending << local_reset;
    SC_THREAD(reader); sensitive << clk.pos(); reset_signal_is(rst_bar,false);
  }

  void request() {
    in1.rdy = pending.read()!=0 && (!local_reset.read() || decision_first);
  }

  void reader() {
    pending = 0; retired = 0; sample = 0; success = false; start = false;
    wait(); wait();
    pending = 1;
    bool held = false;
    while (true) {
      wait();
      retired = 0; success = false; start = false;
      if (in1.rdy.read()) {
        retired = pending.read();
        success = in1.vld.read();
        if (in1.vld.read()) sample = in1.dat.read();
        pending = 0;
      }
      if (local_reset.read()) {
        pending = 0; sample = 0; held = true;
      } else if (held) {
        held = false; start = true; pending = 2;
      }
    }
  }
};
