#pragma once
#include "../rules_common/edge_fifo.h"

enum mapping { complement, before_issue, withdraw, late_open };

// One byte and no storage in the gate. GQ1 owns the upstream request.
// GQ2 owns the physical downstream valid after the grant.
struct dut : sc_module {
  sc_in<bool> SC_NAMED(clk), SC_NAMED(rst_bar), SC_NAMED(gate);
  msg_out<word_t> SC_NAMED(out1);
  sc_signal<bool> SC_NAMED(pending), SC_NAMED(granted);
  sc_signal<bool> SC_NAMED(request), SC_NAMED(mirror);
  const mapping form;

  SC_HAS_PROCESS(dut);
  dut(sc_module_name name,mapping f) : sc_module(name),form(f) {
#ifndef __SYNTHESIS__
    out1.enable_port_access();
#endif
    SC_METHOD(drive); sensitive << pending << gate << granted << out1.rdy;
    SC_THREAD(owner); sensitive << clk.pos(); reset_signal_is(rst_bar,false);
  }

  void drive() {
    const bool permit = gate.read() || granted.read();
    const bool v = pending.read() && permit;
    out1.dat = 42; out1.vld = v;
    request = form==complement ? pending.read() : v;
    mirror = out1.rdy.read() && (form!=complement || gate.read());
  }

  void owner() {
    pending = false; granted = false;
    wait();
    pending = true;
    while (true) {
      wait();
      if (request.read() && mirror.read()) {
        pending = false; granted = false;
      } else if (request.read() && (form==before_issue || form==late_open)) {
        granted = true;
      }
    }
  }
};
