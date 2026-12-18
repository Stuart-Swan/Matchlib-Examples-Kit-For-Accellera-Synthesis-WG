#pragma once
#include "../rules_common/edge_fifo.h"

enum design { cascade, registered, atomic_choice };

// Core.RegSeq and L.4. Model the decision horizons explicitly. The
// sequential cascade is an intentionally unsupported control.
struct dut : sc_module {
  sc_in<bool> SC_NAMED(clk), SC_NAMED(rst_bar);
  msg_in<word_t> SC_NAMED(a), SC_NAMED(b);
  msg_out<word_t> SC_NAMED(result);
  sc_signal<bool> SC_NAMED(poll_a), SC_NAMED(poll_b), SC_NAMED(choose);
  enum stage { idle, first, fallback };
  sc_signal<unsigned> SC_NAMED(phase);
  const design kind;

  SC_HAS_PROCESS(dut);
  dut(sc_module_name name,design d) : sc_module(name),kind(d) {
#ifndef __SYNTHESIS__
    a.enable_port_access(); b.enable_port_access();
#endif
    SC_METHOD(evaluate); sensitive << phase << a.vld;
    SC_THREAD(run); sensitive << clk.pos(); reset_signal_is(rst_bar,false);
  }

  // A decision record distinguishes a failed poll from no attempted poll.
  bool try_a() { poll_a=true; a.rdy=true; return a.vld.read(); }
  void try_b() { poll_b=true; b.rdy=true; }

  void evaluate() {
    poll_a=false; poll_b=false; choose=false;
    a.rdy=false; b.rdy=false;
    if (phase.read()==fallback) {
      try_b();
    } else if (phase.read()==first) {
      switch (kind) {
        case cascade:
          if (!try_a()) try_b();           // B issue uses the current miss.
          break;
        case registered:
          try_a();                         // No B decision on this horizon.
          break;
        case atomic_choice:
          choose=true;                     // One A-priority selection over both offers.
          a.rdy=true; b.rdy=!a.vld.read();
          break;
      }
    }
  }

  void run() {
    result.reset_push(); phase=idle;
    wait();
    phase=first;
    wait();
    if (kind==registered && !a.vld.read()) {
      phase=fallback;
      wait();
    }
    word_t code=0;                        // 0 reports no successful input.
    if (a.rdy.read() && a.vld.read()) code=a.dat.read();
    if (b.rdy.read() && b.vld.read()) code=b.dat.read();
    phase=idle;
    result.push(code);
  }
};
