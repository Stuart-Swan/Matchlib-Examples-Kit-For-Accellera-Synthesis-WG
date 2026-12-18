#pragma once
#include "../rules_common/edge_fifo.h"

// P and Q either complete separate initial waits or participate in the
// same sync. Their direct-input evaluations follow the real anchor.
struct dut : sc_module {
  sc_in<bool> SC_NAMED(clk), SC_NAMED(rst_bar);
  sc_in<word_t> SC_NAMED(cfg);
  sync_out<> SC_NAMED(left);
  sync_in<> SC_NAMED(right);
  sc_signal<unsigned> SC_NAMED(p_done), SC_NAMED(q_done);
  sc_signal<word_t> SC_NAMED(p_value), SC_NAMED(q_value);
  const bool paired;
  const int first;

  SC_HAS_PROCESS(dut);
  dut(sc_module_name name,bool pair,int t) : sc_module(name),paired(pair),first(t) {
    SC_THREAD(p); sensitive << clk.pos(); reset_signal_is(rst_bar,false);
    SC_THREAD(q); sensitive << clk.pos(); reset_signal_is(rst_bar,false);
  }

  void p() {
    left.reset_push(); p_done = 0; p_value = 0;
    wait();
    if (paired) {
      wait(3);
      left.sync();
    } else wait(first);
    p_done = 1;
    wait();
    p_value = cfg.read();
    if (paired) { left.sync(); p_done = 2; }
  }

  void q() {
    right.reset_pop(); q_done = 0; q_value = 0;
    wait();
    if (paired) {
      wait(first-1);
      right.sync();
    } else wait(first);
    q_done = 1;
    wait();
    q_value = cfg.read();
    if (paired) { right.sync(); q_done = 2; }
  }
};
