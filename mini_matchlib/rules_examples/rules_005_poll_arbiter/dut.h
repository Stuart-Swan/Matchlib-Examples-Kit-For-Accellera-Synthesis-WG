#pragma once
#include "../rules_common/edge_fifo.h"

// Appendix L, "A non-blocking arbiter remembers an earlier poll".
// Each collector stops after its first success. A grant samples ONLY
// registered holding bits. No path from a third poll to this decision.
struct dut : sc_module {
  sc_in<bool> SC_NAMED(clk);
  sc_in<bool> SC_NAMED(rst_bar);
  msg_in<word_t> SC_NAMED(a);
  msg_in<word_t> SC_NAMED(b);
  sc_signal<bool> SC_NAMED(full_a);
  sc_signal<bool> SC_NAMED(full_b);
  sc_signal<word_t> SC_NAMED(word_a);
  sc_signal<word_t> SC_NAMED(word_b);
  sc_signal<unsigned> SC_NAMED(tries_a);
  sc_signal<unsigned> SC_NAMED(tries_b);
  sc_signal<unsigned> SC_NAMED(grant);  // 0 none, 1 A, 2 B
  const int first;

  SC_HAS_PROCESS(dut);
  dut(sc_module_name name, int first_poll) : sc_module(name), first(first_poll) {
    SC_THREAD(collect_a);
    sensitive << clk.pos();
    reset_signal_is(rst_bar, false);
    SC_THREAD(collect_b);
    sensitive << clk.pos();
    reset_signal_is(rst_bar, false);
    SC_THREAD(decide);
    sensitive << clk.pos();
    reset_signal_is(rst_bar, false);
  }

  void collect_a() { collect(a, full_a, word_a, tries_a); }
  void collect_b() { collect(b, full_b, word_b, tries_b); }

  void collect(msg_in<word_t>& in, sc_signal<bool>& full,
               sc_signal<word_t>& data, sc_signal<unsigned>& tries) {
    in.reset_pop();
    full = false;
    data = 0;
    tries = 0;
    wait();
#ifdef __SYNTHESIS__
    wait(first - 1);  // CATAPULT_VIEW pop_nb waits one edge internally.
#else
    wait(first);      // DIRECT_PORT inspects the input skid immediately.
#endif
    for (unsigned k = 1; ; ++k) {
      word_t word = 0;
      const bool hit = in.pop_nb(word);
      tries = k;
      if (hit) {
        full = true;
        data = word;
        return;
      }
#ifndef __SYNTHESIS__
      wait();         // One attempt per cycle in either build.
#endif
    }
  }

  void decide() {
    grant = 0;
    wait();
    wait(first + 2);
    grant = full_a.read() ? 1 : full_b.read() ? 2 : 0;
  }
};
