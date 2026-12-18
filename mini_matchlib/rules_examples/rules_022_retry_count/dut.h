#pragma once
#include "../rules_common/edge_fifo.h"

// One bit per eligible attempt, starting with bit 0 for edge 1.
// On this internal link the requested capacity is exactly zero.
struct dut : sc_module {
  sc_in<bool> SC_NAMED(clk), SC_NAMED(rst_bar);
  msg_in<word_t> SC_NAMED(in1);
  msg_out<word_t> SC_NAMED(report);
  sc_signal<unsigned> SC_NAMED(misses);
  sc_signal<bool> SC_NAMED(got);
  const unsigned attempts;

  SC_HAS_PROCESS(dut);
  dut(sc_module_name name,unsigned mask) : sc_module(name), attempts(mask) {
#ifndef __SYNTHESIS__
    in1.enable_port_access();  // No autonomous input skid on the rendezvous.
#endif
    SC_THREAD(collect);
    sensitive << clk.pos();
    reset_signal_is(rst_bar,false);
  }

  bool try_read(word_t& word) {
#ifdef __SYNTHESIS__
    return in1.pop_nb(word);
#else
    in1.rdy = true;
    wait();
    in1.rdy = false;
    if (!in1.vld) return false;
    word = in1.dat.read();
    return true;
#endif
  }

  void collect() {
#ifdef __SYNTHESIS__
    in1.reset_pop();
#else
    in1.rdy = false;
#endif
    report.reset_push();
    misses = 0; got = false;
    wait();
    unsigned failures = 0;
    for (unsigned bit=1; bit<=128; bit<<=1) {
      if (!(attempts & bit)) { wait(); continue; }
      word_t data = 0;
      if (try_read(data)) {
        got = true;
        report.push(data);
        report.push(word_t(failures));
        return;
      }
      misses = ++failures;
    }
  }
};
