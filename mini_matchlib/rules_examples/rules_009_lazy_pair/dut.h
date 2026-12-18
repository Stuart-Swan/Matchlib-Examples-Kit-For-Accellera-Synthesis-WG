#pragma once
#include "../rules_common/edge_fifo.h"

// Appendix K, atomic-batch case of K.CT.LazySimulation.Example.
// head_c and head_e are the two FIFO heads. Only c has optional staging.
// One complete group is issued. There is no demand for a second c item.
struct dut : sc_module {
  sc_in<bool> SC_NAMED(clk);
  sc_in<bool> SC_NAMED(rst_bar);
  msg_in<word_t> SC_NAMED(head_c);
  msg_in<word_t> SC_NAMED(head_e);
  sc_signal<bool> SC_NAMED(pending);
  sc_signal<bool> SC_NAMED(first_valid);
  sc_signal<bool> SC_NAMED(last_valid);
  sc_signal<word_t> SC_NAMED(first);
  sc_signal<word_t> SC_NAMED(last);
  sc_signal<bool> SC_NAMED(move);
  sc_signal<bool> SC_NAMED(c_vld);
  sc_signal<bool> SC_NAMED(c_rdy);
  sc_signal<word_t> SC_NAMED(c_dat);
  sc_signal<bool> SC_NAMED(retired);
  sc_signal<word_t> SC_NAMED(value_c);
  sc_signal<word_t> SC_NAMED(value_e);
  const bool staged;

  SC_HAS_PROCESS(dut);
  dut(sc_module_name name, bool use_staging) : sc_module(name), staged(use_staging) {
#ifndef __SYNTHESIS__
    head_c.enable_port_access();
    head_e.enable_port_access();
#endif
    SC_METHOD(coupler);
    sensitive << pending << head_c.vld << head_c.dat << head_e.vld
              << first_valid << last_valid << last;
    SC_THREAD(main);
    sensitive << clk.pos();
    reset_signal_is(rst_bar, false);
  }

  void coupler() {
    const bool request = pending.read();
    const bool available = staged ? last_valid.read() : head_c.vld.read();
    // Each physical read sees the other resource. Both handshakes retire
    // together. No data on either leg is needed to issue the batch itself.
    c_vld = available;
    c_dat = staged ? last.read() : head_c.dat.read();
    c_rdy = request && head_e.vld.read();
    head_e.rdy = request && available;

    // With exactly one c demand, a staged resident already owns it.
    // Advance the matching item independently of e. Never stage its successor.
    if (staged) {
      head_c.rdy = request && !first_valid.read() && !last_valid.read();
      move = request && first_valid.read() && !last_valid.read();
    } else {
      head_c.rdy = request && head_e.vld.read();
      move = false;
    }
  }

  void main() {
    pending = false;
    first_valid = false;
    last_valid = false;
    first = 0;
    last = 0;
    retired = false;
    value_c = 0;
    value_e = 0;
    wait();
    wait(2);                      // Independent local preparation.
    pending = true;               // Batch is pending for edge 3.
    wait();
    while (true) {
      if (staged && head_c.vld.read() && head_c.rdy.read()) {
        first = head_c.dat.read();
        first_valid = true;
      }
      if (move.read()) {
        last = first.read();
        last_valid = true;
        first_valid = false;
      }
      if (c_vld.read() && c_rdy.read() && head_e.vld.read() && head_e.rdy.read()) {
        value_c = c_dat.read();
        value_e = head_e.dat.read();
        retired = true;
        pending = false;
        last_valid = false;
      }
      wait();
    }
  }
};
