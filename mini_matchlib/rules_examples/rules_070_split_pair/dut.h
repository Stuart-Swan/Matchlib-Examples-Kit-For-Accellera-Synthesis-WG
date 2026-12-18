#pragma once
#include "../rules_common/edge_fifo.h"
using pair_t = sc_uint<16>;

// F_A = C_A = 1. A word in the Pop's reserved slot still costs credit.
// The negative control uses physical queue space alone.
struct a_fifo : sc_module {
  sc_in<bool> SC_NAMED(clk), SC_NAMED(rst_bar), SC_NAMED(held);
  msg_in<word_t> SC_NAMED(put);
  msg_out<word_t> SC_NAMED(head);
  sc_signal<bool> SC_NAMED(full);
  sc_signal<word_t> SC_NAMED(data);
  const bool early_credit;

  SC_HAS_PROCESS(a_fifo);
  a_fifo(sc_module_name name,bool early) : sc_module(name),early_credit(early) {
#ifndef __SYNTHESIS__
    put.enable_port_access(); head.enable_port_access();
#endif
    SC_METHOD(drive); sensitive << rst_bar << full << data << held;
    SC_THREAD(store); sensitive << clk.pos(); reset_signal_is(rst_bar,false);
  }

  void drive() {
    put.rdy = rst_bar.read() && !full.read() && (early_credit || !held.read());
    head.vld = rst_bar.read() && full.read();
    head.dat = data.read();
  }

  void store() {
    full = false; data = 0;
    wait();
    while (true) {
      if (head.vld.read() && head.rdy.read()) full = false;
      if (put.vld.read() && put.rdy.read()) {
        full = true; data = put.dat.read();
      }
      wait();
    }
  }
};

struct dut : sc_module {
  sc_in<bool> SC_NAMED(clk), SC_NAMED(rst_bar), SC_NAMED(guard);
  msg_in<word_t> SC_NAMED(a), SC_NAMED(b);
  msg_out<pair_t> SC_NAMED(result);
  sc_signal<bool> SC_NAMED(pending), SC_NAMED(held), SC_NAMED(capture), SC_NAMED(joint);
  sc_signal<word_t> SC_NAMED(slot);

  SC_CTOR(dut) {
#ifndef __SYNTHESIS__
    a.enable_port_access(); b.enable_port_access();
#endif
    SC_METHOD(select_path); sensitive << pending << held << guard << a.vld << b.vld;
    SC_THREAD(consume); sensitive << clk.pos(); reset_signal_is(rst_bar,false);
  }

  void select_path() {
    // A may read locally. B can only read with the full retirement unit.
    const bool read_a = pending.read() && !held.read();
    const bool can_join = pending.read() && guard.read() && (held.read() || a.vld.read());
    a.rdy = read_a;
    b.rdy = can_join;
    joint = can_join && b.vld.read();
    capture = read_a && a.vld.read() && !(can_join && b.vld.read());
  }

  void consume() {
    pending = false; held = false; slot = 0; result.reset_push();
    wait();
    pending = true;
    while (true) {
      wait();
      if (joint.read()) {
        pair_t pair;
        pair.range(15,8) = held.read() ? slot.read() : a.dat.read();
        pair.range(7,0) = b.dat.read();
        pending = false; held = false;
        result.push(pair);
        return;
      }
      if (capture.read()) {
        slot = a.dat.read(); held = true;     // Both Pops remain pending.
      }
    }
  }
};
