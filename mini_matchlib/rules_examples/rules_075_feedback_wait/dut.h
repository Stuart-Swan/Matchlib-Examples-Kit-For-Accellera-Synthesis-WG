#pragma once
#include "../rules_common/edge_fifo.h"

// Each station sends two words before attempting either receive.
// The counters are API returns. The testbench counts physical transfers.
struct station : sc_module {
  sc_in<bool> SC_NAMED(clk), SC_NAMED(rst_bar);
  msg_in<word_t> SC_NAMED(rx);
  msg_out<word_t> SC_NAMED(tx);
  sc_signal<unsigned> SC_NAMED(sent), SC_NAMED(reads);
  sc_signal<word_t> SC_NAMED(first), SC_NAMED(second);
  const unsigned base;

  SC_HAS_PROCESS(station);
  station(sc_module_name name,unsigned value) : sc_module(name),base(value) {
    SC_THREAD(run); sensitive << clk.pos(); reset_signal_is(rst_bar,false);
  }

  void run() {
    tx.reset_push(); rx.reset_pop();
    sent = 0; reads = 0; first = 0; second = 0;
    wait();
    tx.push(base); sent = 1;
    tx.push(base+1); sent = 2;
    first = rx.pop(); reads = 1;
    second = rx.pop(); reads = 2;
  }
};
