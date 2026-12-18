#pragma once
#include "../rules_common/edge_fifo.h"

enum profile { prepared, defer_prep, late_prep, wait_grant, guess_grant };

// A pending Push precedes a paired sync. The latter's preparation is
// independent of the Push result. In the last two trials an arbiter
// can withhold the Push grant even when the FIFO advertises space.
struct dut : sc_module {
  sc_in<bool> SC_NAMED(clk), SC_NAMED(rst_bar), SC_NAMED(competing);
  msg_out<word_t> SC_NAMED(put);
  sync_in<> SC_NAMED(s);
  sc_signal<bool> SC_NAMED(grant), SC_NAMED(target), SC_NAMED(prep);
  sc_signal<bool> SC_NAMED(filling), SC_NAMED(retired), SC_NAMED(offered), SC_NAMED(done);
  const profile mode;

  SC_HAS_PROCESS(dut);
  dut(sc_module_name name,profile m) : sc_module(name),mode(m) {
#ifndef __SYNTHESIS__
    put.enable_port_access();
#endif
    SC_METHOD(arbitrate); sensitive << competing;
    SC_METHOD(drive); sensitive << filling << target << grant << put.rdy
                                << prep << retired << offered << done;
    SC_THREAD(run); sensitive << clk.pos(); reset_signal_is(rst_bar,false);
  }

  void arbitrate() { grant = !competing.read(); }

  void drive() {
    put.vld = filling.read() || (target.read() && grant.read());
    put.dat = filling.read() ? 17 : 42;
    // Only the ungated case can rely on old space alone. guess_grant
    // deliberately applies that shortcut to a path with an arbiter.
    const bool predict = mode!=wait_grant && target.read() && put.rdy.read();
    s.rdy = !done.read() && (offered.read() || (prep.read() && (retired.read() || predict)));
  }

  void run() {
    filling = false; target = false; prep = false; retired = false;
    offered = false; done = false;
    wait();
    filling = true;
    wait();
    filling = false; target = true;
    prep = mode!=defer_prep && mode!=late_prep;
    while (true) {
      wait();
      if (target.read() && put.vld.read() && put.rdy.read()) {
        target = false; retired = true;
        if (mode==defer_prep) prep = true;
      }
      if (mode==late_prep && target.read()) prep = true;
      if (s.rdy.read()) {
        offered = true;
        if (s.vld.read()) done = true;
      }
    }
  }
};
