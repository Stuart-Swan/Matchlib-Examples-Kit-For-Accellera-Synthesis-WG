#pragma once
#include "../rules_common/edge_fifo.h"

enum handoff { immediate, delayed, ownerless, poll };

// A ready/valid output whose request is process-owned. The closing
// unary sync is prepared before the last blocking transfer.
struct dut : sc_module {
  sc_in<bool> SC_NAMED(clk), SC_NAMED(rst_bar);
  msg_out<word_t> SC_NAMED(out1);
  sc_signal<unsigned> SC_NAMED(owner);
  sc_signal<bool> SC_NAMED(issue), SC_NAMED(release), SC_NAMED(returned), SC_NAMED(hit);
  const handoff next;

  SC_HAS_PROCESS(dut);
  dut(sc_module_name name,handoff h) : sc_module(name),next(h) {
#ifndef __SYNTHESIS__
    out1.enable_port_access();
#endif
    SC_METHOD(fence); sensitive << owner << out1.vld << out1.rdy;
    SC_THREAD(send); sensitive << clk.pos(); reset_signal_is(rst_bar,false);
  }

  void fence() {
    release = owner.read()==1 && out1.vld.read() && out1.rdy.read();
  }

  void send() {
    owner = 0; issue = false; out1.vld = false; out1.dat = 0;
    returned = false; hit = false;
    wait();
    owner = 1; issue = true; out1.vld = true; out1.dat = 37;
    do { wait(); issue = false; } while (!release.read());

    // The previous owner is gone. A delayed successor leaves a gap.
    if (next==delayed || next==ownerless) {
      owner = 0;
      out1.vld = next==ownerless;     // Deliberate bad schedule.
      wait();
    }
    owner = 2; issue = true; out1.vld = true; out1.dat = 37;
    do { wait(); issue = false; } while (next!=poll && !out1.rdy.read());
    returned = true; hit = out1.rdy.read();
    owner = 0; out1.vld = false;
  }
};
