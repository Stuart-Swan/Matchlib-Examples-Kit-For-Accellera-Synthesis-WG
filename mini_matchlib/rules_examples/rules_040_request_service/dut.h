#pragma once
#include "../rules_common/edge_fifo.h"

// Sequential Push at a fixed control site. A first, optional Push of 17
// fills the test FIFO. The next request has a different owner and byte.
struct dut : sc_module {
  sc_in<bool> SC_NAMED(clk), SC_NAMED(rst_bar), SC_NAMED(operand), SC_NAMED(gate);
  msg_out<word_t> SC_NAMED(out);
  sc_signal<bool> SC_NAMED(started), SC_NAMED(at_site), SC_NAMED(intent), SC_NAMED(sent);
  const bool prefill, omit;

  SC_HAS_PROCESS(dut);
  dut(sc_module_name name,bool full,bool silent)
    : sc_module(name),prefill(full),omit(silent) {
#ifndef __SYNTHESIS__
    out.enable_port_access();
#endif
    SC_METHOD(drive);
    sensitive << rst_bar << started << at_site << sent << operand << gate;
    SC_THREAD(owner);
    sensitive << clk.pos();
    reset_signal_is(rst_bar,false);
  }

  void drive() {
    const bool target=at_site && operand && !sent && !omit;
    intent=target;
    out.vld=rst_bar && started && (at_site ? target && gate : prefill);
    out.dat=at_site ? 42 : 17;
  }

  void owner() {
    started=false; at_site=false; sent=false;
    wait();
    started=true;
    wait();                    // Setup on edge 1. Target at site from 2.
    at_site=true;
    while (true) {
      wait();
      if (out.vld && out.rdy) sent=true;
    }
  }
};
