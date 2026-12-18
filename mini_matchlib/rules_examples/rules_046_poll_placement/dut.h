#pragma once
#include "../rules_common/edge_fifo.h"

// The poll and the independent sender belong to separate processes.
struct dut : sc_module {
  sc_in<bool> SC_NAMED(clk), SC_NAMED(rst_bar);
  msg_in<word_t> SC_NAMED(in1);
  msg_out<word_t> SC_NAMED(out1);
  sc_signal<word_t> SC_NAMED(q), SC_NAMED(z);
  sc_signal<unsigned> SC_NAMED(retired);
  sc_signal<bool> SC_NAMED(success);
  const bool with_transfer;

  SC_HAS_PROCESS(dut);
  dut(sc_module_name name, bool together) : sc_module(name), with_transfer(together) {
#ifndef __SYNTHESIS__
    in1.enable_port_access();
#endif
    SC_METHOD(network); sensitive << q;
    SC_THREAD(poll); sensitive << clk.pos(); reset_signal_is(rst_bar,false);
    SC_THREAD(send); sensitive << clk.pos(); reset_signal_is(rst_bar,false);
  }

  void network() { z = q.read() + 1; }

  void poll() {
    retired = 0; success = false; q = 6;
#ifdef __SYNTHESIS__
    in1.reset_pop();
#else
    in1.rdy = false;
#endif
    wait();
    for (unsigned i=1; i<=2; ++i) {
      word_t value = 0;
#ifdef __SYNTHESIS__
      const bool hit = in1.pop_nb(value);
#else
      in1.rdy = true;
      wait();
      in1.rdy = false;
      const bool hit = in1.vld.read();
      if (hit) value = in1.dat.read();
#endif
      if (hit) q = value;
      success = hit;
      retired = i;
    }
  }

  void send() {
    out1.reset_push();
    wait();
    if (with_transfer) out1.push(42);
  }
};
