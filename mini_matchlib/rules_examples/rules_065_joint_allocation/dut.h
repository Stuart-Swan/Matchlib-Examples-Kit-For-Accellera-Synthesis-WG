#pragma once
#include "../rules_common/edge_fifo.h"

enum control { correct, revoke_current, leak, close_early };

// A single shared producer feeds two one-word banks. The next bank
// belongs exclusively to the interval following s. A write consumes
// exactly one grant even if faulty selection enables both paths.
struct dut : sc_module {
  sc_in<bool> SC_NAMED(clk), SC_NAMED(rst_bar), SC_NAMED(window), SC_NAMED(pause);
  msg_in<word_t> SC_NAMED(put);
  msg_out<word_t> SC_NAMED(get);
  sync_in<> SC_NAMED(s);
  sc_signal<bool> SC_NAMED(full_a), SC_NAMED(full_b), SC_NAMED(closed);
  sc_signal<word_t> SC_NAMED(a), SC_NAMED(b);
  sc_signal<bool> SC_NAMED(sel_now), SC_NAMED(sel_next), SC_NAMED(now), SC_NAMED(future);
  sc_signal<bool> SC_NAMED(pending), SC_NAMED(served), SC_NAMED(held);
  const control mode;

  SC_HAS_PROCESS(dut);
  dut(sc_module_name name,control c) : sc_module(name),mode(c) {
#ifndef __SYNTHESIS__
    put.enable_port_access(); get.enable_port_access();
#endif
    SC_METHOD(route);
    sensitive << full_a << full_b << a << b << closed << rst_bar << pending
              << served << held << window << pause << put.vld;
    SC_THREAD(store); sensitive << clk.pos(); reset_signal_is(rst_bar,false);
  }

  void route() {
    const bool waiting = pending.read() && !closed.read();
    // The ordinary current path has no independent grant. Its old
    // space and the request are available to the prepared offer logic.
    const bool predict = waiting && window.read() && put.vld.read() && !full_a.read();
    const bool select_a = rst_bar.read() && !closed.read() &&
                          !(mode==revoke_current && pause.read()) &&
                          !(mode==close_early && predict);
    const bool select_b = rst_bar.read() && ((closed.read() && served.read()) ||
                          (mode==leak && waiting && window.read()));
    const bool term_a = select_a && !full_a.read();
    const bool term_b = select_b && !full_b.read();
    sel_now = select_a; sel_next = select_b;
    now = term_a; future = term_b;
    put.rdy = term_a || term_b;
    s.rdy = waiting && (held.read() || predict || (served.read() && window.read()));
    get.vld = full_a.read() || full_b.read();
    get.dat = full_a.read() ? a.read() : b.read();
  }

  void store() {
    full_a = false; full_b = false; a = 0; b = 0;
    pending = false; closed = false; held = false; served = false;
    wait();
    while (true) {
      wait();
      if (get.vld.read() && get.rdy.read()) {
        if (full_a.read()) full_a = false;
        else full_b = false;
      }
      if (put.vld.read() && put.rdy.read()) {
        if (now.read()) { a = put.dat.read(); full_a = true; }
        else { b = put.dat.read(); full_b = true; }
        if (!pending.read() && !closed.read()) pending = true;
        else if (pending.read()) served = true;
      }
      if (s.rdy.read()) {
        held = !s.vld.read();
        if (s.vld.read()) { closed = true; pending = false; }
      }
    }
  }
};
