#pragma once
#include "../rules_common/edge_fifo.h"

// The target has restored access from the start of this interval.
// There is no reservation for the interval following the closing sync.
enum behavior { preserve, drop_on_reach, drop_on_offer, premature_marker };

struct dut : sc_module {
  sc_in<bool> SC_NAMED(clk), SC_NAMED(rst_bar);
  msg_out<word_t> SC_NAMED(q);
  sync_out<> SC_NAMED(s);
  sc_signal<bool> SC_NAMED(reached_q), SC_NAMED(reached_s), SC_NAMED(prepared);
  sc_signal<bool> SC_NAMED(allocated), SC_NAMED(retired), SC_NAMED(closed);
  const behavior mode;
  const bool issue_early;

  SC_HAS_PROCESS(dut);
  dut(sc_module_name name,behavior b,bool early)
    : sc_module(name),mode(b),issue_early(early) {
#ifndef __SYNTHESIS__
    q.enable_port_access();
#endif
    SC_METHOD(route); sensitive << reached_s << s.vld << closed << rst_bar;
    SC_THREAD(owner); sensitive << clk.pos(); reset_signal_is(rst_bar,false);
  }

  void route() {
    const bool revoke = (mode==drop_on_reach && reached_s.read()) ||
                        (mode==drop_on_offer && s.vld.read());
    allocated = rst_bar.read() && !closed.read() && !revoke;
  }

  void owner() {
    reached_q = false; reached_s = false; prepared = false;
    retired = false; closed = false;
    q.vld = false; q.dat = 0; s.vld = false;
    wait();
    reached_q = true;
    if (mode==premature_marker) { reached_q = false; reached_s = true; }
    wait();
    // In the ordinary path q was reached one window earlier. Preparation
    // of this fixed sync descriptor uses no result of q.
    reached_q = true; reached_s = true; prepared = true;
    q.dat = 58;
    if (issue_early) q.vld = true;
    for (unsigned e=2; ; ++e) {
      wait();
      if (e==2) s.vld = true;
      if (!issue_early && e==3) q.vld = true;
      if (q.vld.read() && q.rdy.read()) {
        retired = true; q.vld = false;
      }
      if (s.vld.read() && s.rdy.read()) {
        closed = true; s.vld = false;
      }
    }
  }
};
