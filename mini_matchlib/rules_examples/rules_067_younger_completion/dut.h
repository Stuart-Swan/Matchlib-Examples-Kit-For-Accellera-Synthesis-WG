#pragma once
#include "../rules_common/edge_fifo.h"

enum allocation { separate, overwrite_value, overwrite_owner };

// Two independent, ordered blocking Pushes were admitted before the
// first settling point. The older operation still needs its saved operand.
struct dut : sc_module {
  sc_in<bool> SC_NAMED(clk), SC_NAMED(rst_bar);
  msg_out<word_t> SC_NAMED(a), SC_NAMED(b), SC_NAMED(report);
  sc_signal<word_t> SC_NAMED(live), SC_NAMED(younger), SC_NAMED(used);
  sc_signal<unsigned> SC_NAMED(owner), SC_NAMED(used_owner);
  sc_signal<bool> SC_NAMED(evaluated);
  const allocation mode;

  SC_HAS_PROCESS(dut);
  dut(sc_module_name name,allocation m) : sc_module(name),mode(m) {
#ifndef __SYNTHESIS__
    a.enable_port_access(); b.enable_port_access();
#endif
    SC_THREAD(run); sensitive << clk.pos(); reset_signal_is(rst_bar,false);
  }

  void run() {
    a.vld = false; a.dat = 0; b.vld = false; b.dat = 0;
    live = 0; younger = 0; used = 0; owner = 0; used_owner = 0;
    evaluated = false; report.reset_push();
    wait();
    live = 40; owner = 1;
    a.dat = 11; a.vld = true;
    wait(SC_ZERO_TIME);
    b.dat = 40; b.vld = true;
    bool old_pending = true, young_pending = true;
    while (old_pending || young_pending) {
      wait();
      if (young_pending && b.rdy.read()) {
        young_pending = false; b.vld = false;
        younger = b.dat.read();              // Retire already-issued work.
        if (mode==overwrite_value) live = b.dat.read()+1;
        if (mode==overwrite_owner) {
          live = b.dat.read();               // Equal bits, different writer.
          owner = 2;
        }
      }
      if (old_pending && a.rdy.read()) {
        old_pending = false; a.vld = false;
      }
    }
    // First legal window after both have committed.
    used = live.read(); used_owner = owner.read(); evaluated = true;
    report.push(live.read()+2);
  }
};
