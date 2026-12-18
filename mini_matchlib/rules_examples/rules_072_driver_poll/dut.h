#pragma once
#include "../rules_common/edge_fifo.h"

// The driver is scheduled twice (three edges apart), or never.
// Use either a direct one-edge request or the ordinary library poll.
struct dut : sc_module {
  sc_in<bool> SC_NAMED(clk), SC_NAMED(rst_bar);
  msg_out<word_t> SC_NAMED(tx);
  msg_in<word_t> SC_NAMED(rx);
  sc_signal<unsigned> SC_NAMED(calls), SC_NAMED(reads);
  sc_signal<word_t> SC_NAMED(data);
  const unsigned first;
  const bool library;

  SC_HAS_PROCESS(dut);
  dut(sc_module_name name,unsigned start,bool api)
    : sc_module(name),first(start),library(api) {
#ifndef __SYNTHESIS__
    if (!library) rx.enable_port_access();
#endif
    SC_THREAD(producer); sensitive << clk.pos(); reset_signal_is(rst_bar,false);
    SC_THREAD(driver); sensitive << clk.pos(); reset_signal_is(rst_bar,false);
  }

  void producer() {
    tx.reset_push(); wait();
    tx.push(17); tx.push(42);
  }

  void driver() {
    calls = 0; reads = 0; data = 0;
    if (library) rx.reset_pop(); else rx.rdy = false;
    wait();
    if (!first) { while (true) wait(); }
    wait(first-1);
    for (unsigned i=1; i<=2; ++i) {
      word_t w = 0;
      bool hit;
      if (library) {
#ifndef __SYNTHESIS__
        wait();                           // DIRECT_PORT polls immediately.
#endif
        hit = rx.pop_nb(w);               // CATAPULT_VIEW waits internally.
      } else {
        rx.rdy = true; wait();
        hit = rx.vld.read(); w = rx.dat.read();
        rx.rdy = false;
      }
      calls = i;
      if (hit) { data = w; reads = reads.read()+1; }
      if (i==1) wait(2);
    }
  }
};
