#pragma once
#include "../rules_common/edge_fifo.h"
using pair_t = sc_uint<16>;

// B.CT.Joint. A feeds a retained slot. B is the direct rendezvous peer.
// The bypass switch deliberately tests the boundary of B.CT.Compatibility.
struct dut : sc_module {
  sc_in<bool> SC_NAMED(clk), SC_NAMED(rst_bar), SC_NAMED(guard);
  msg_in<word_t> SC_NAMED(a), SC_NAMED(b);
  msg_out<pair_t> SC_NAMED(result);
  sc_signal<bool> SC_NAMED(pending), SC_NAMED(held), SC_NAMED(joint);
  sc_signal<word_t> SC_NAMED(slot);
  const bool bypass;

  SC_HAS_PROCESS(dut);
  dut(sc_module_name name,bool direct) : sc_module(name),bypass(direct) {
#ifndef __SYNTHESIS__
    a.enable_port_access(); b.enable_port_access();
#endif
    SC_METHOD(select); sensitive << pending << held << a.vld << b.vld << guard;
    SC_THREAD(run); sensitive << clk.pos(); reset_signal_is(rst_bar,false);
  }

  void select() {
    a.rdy = pending.read() && !held.read();
    const bool resource = held.read() || (bypass && a.vld.read());
    const bool accept = pending.read() && guard.read() && resource;
    b.rdy = accept;
    joint = accept && b.vld.read();
  }

  void run() {
    result.reset_push(); pending = false; held = false; slot = 0;
    wait();
    pending = true;
    do {
      wait();
      if (joint.read()) {
        pair_t pair;
        pair.range(15,8) = held.read() ? slot.read() : a.dat.read();
        pair.range(7,0) = b.dat.read();
        held = false; pending = false;
        result.push(pair);
        return;
      }
      if (a.rdy.read() && a.vld.read()) {
        slot = a.dat.read();
        held = true;                // Local capture leaves both Pops pending.
      }
    } while (true);
  }
};
