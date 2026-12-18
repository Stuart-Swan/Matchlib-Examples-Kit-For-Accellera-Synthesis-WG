#pragma once
#include "../rules_common/edge_fifo.h"

// Q.CT.Retry. Attempts are distinct. The obligation to deliver byte 42
// with key 7 persists. A local guard takes three service steps to open.
enum behavior { normal, rekey, debit, replenish, visible_count };

struct dut : sc_module {
  sc_in<bool> SC_NAMED(clk), SC_NAMED(rst_bar);
  msg_out<word_t> SC_NAMED(tx), SC_NAMED(report);
  sc_signal<unsigned> SC_NAMED(key), SC_NAMED(misses), SC_NAMED(remaining);
  sc_signal<bool> SC_NAMED(live), SC_NAMED(credit);
  const behavior mode;
  const unsigned stride;

  SC_HAS_PROCESS(dut);
  dut(sc_module_name name,behavior b,unsigned step)
    : sc_module(name),mode(b),stride(step) {
#ifndef __SYNTHESIS__
    tx.enable_port_access();
#endif
    SC_THREAD(run); sensitive << clk.pos(); reset_signal_is(rst_bar,false);
    SC_THREAD(guard); sensitive << clk.pos(); reset_signal_is(rst_bar,false);
  }

  void guard() {
    remaining=3;
    wait();
    while (true) {
      wait();
      const bool miss=tx.vld.read() && !tx.rdy.read();
      if (mode==replenish && miss) remaining=3;
      else if (remaining.read()) remaining=remaining.read()-1;
    }
  }

  void run() {
    report.reset_push();
#ifdef __SYNTHESIS__
    tx.reset_push();
#else
    tx.vld=false; tx.dat=0;
#endif
    live=false; credit=true; key=7; misses=0;
    wait();
    live=true;
    bool available=true;
    for (unsigned e=1;;++e) {
      if (!available || (e-1)%stride) { wait(); continue; }
#ifdef __SYNTHESIS__
      const bool ok=tx.push_nb(42);
#else
      tx.vld=true; tx.dat=42; wait();
      const bool ok=tx.rdy.read();
      tx.vld=false;
#endif
      if (ok) {
        live=false; credit=false;
        report.push(mode==visible_count ? 42+misses.read() : 42);
        return;
      }
      misses=misses.read()+1;
      if (mode==rekey) key=key.read()+1;
      if (mode==debit) { available=false; credit=false; }
    }
  }
};
