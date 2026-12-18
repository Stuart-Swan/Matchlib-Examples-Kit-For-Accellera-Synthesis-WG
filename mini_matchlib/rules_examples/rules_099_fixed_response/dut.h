#pragma once
#include "../rules_common/edge_fifo.h"

// Appendix D transactor. This cycle-accurate process uses only pins.
// One outstanding bus read, one guaranteed slot for the response.
struct dut : sc_module {
  sc_in<bool> SC_NAMED(clk), SC_NAMED(rst_bar);
  msg_in<word_t> SC_NAMED(cmd);
  msg_out<word_t> SC_NAMED(result);
  sc_out<bool> SC_NAMED(strobe);
  sc_out<word_t> SC_NAMED(address);
  sc_in<bool> SC_NAMED(valid);
  sc_in<word_t> SC_NAMED(data);

  SC_CTOR(dut) {
#ifndef __SYNTHESIS__
    cmd.enable_port_access(); result.enable_port_access();
#endif
    SC_THREAD(run); sensitive << clk.pos(); reset_signal_is(rst_bar,false);
  }

  void run() {
    cmd.rdy=false; result.vld=false; result.dat=0;
    strobe=false; address=0;
    wait();
    while (true) {
      cmd.rdy=true;
      do { wait(); } while (!cmd.vld.read());
      cmd.rdy=false;
      address=cmd.dat.read(); strobe=true;
      wait();
      strobe=false;
      // Capture a pulse even if the response consumer is stalled.
      // The independent bus monitor enforces the exact two-edge rule.
      do { wait(); } while (!valid.read());
      result.dat=data.read(); result.vld=true;
      do { wait(); } while (!result.rdy.read());
      result.vld=false;
    }
  }
};
