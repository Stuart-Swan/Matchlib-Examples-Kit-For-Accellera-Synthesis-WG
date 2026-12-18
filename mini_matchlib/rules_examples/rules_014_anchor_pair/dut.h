#pragma once
#include "../rules_common/edge_fifo.h"

// J.AnchorBatchPair. The only writer of link is P. A pending write,
// the settled wire and the last retained word have different lifetimes.
struct dut : sc_module {
  sc_in<bool> SC_NAMED(clk);
  sc_in<bool> SC_NAMED(rst_bar);
  sc_in<word_t> SC_NAMED(v);
  sc_in<word_t> SC_NAMED(cfg);
  msg_channel<word_t> SC_NAMED(c);
  sync_channel<> SC_NAMED(g);
  sc_signal<word_t> SC_NAMED(a);
  sc_signal<word_t> SC_NAMED(k);
  sc_signal<word_t> SC_NAMED(pending);
  sc_signal<word_t> SC_NAMED(retained);
  sc_signal<word_t> SC_NAMED(link);
  sc_signal<word_t> SC_NAMED(new_cfg);
  sc_signal<word_t> SC_NAMED(initial_read);
  sc_signal<word_t> SC_NAMED(message);
  sc_signal<word_t> SC_NAMED(at_g);
  sc_signal<word_t> SC_NAMED(at_h);
  sc_signal<bool> SC_NAMED(finished);
  const int message_stall, sync_stall;

  SC_HAS_PROCESS(dut);
  dut(sc_module_name name, int delay_c, int delay_g)
      : sc_module(name), message_stall(delay_c), sync_stall(delay_g) {
#ifndef __SYNTHESIS__
    // c is a rendezvous. No independent acceptance at either port.
    c.disable_spawn_out();
    c.disable_spawn_in();
#endif
    SC_METHOD(drive_link);
    sensitive << g.rdy << g.vld << retained << pending;
    SC_THREAD(P);
    sensitive << clk.pos();
    reset_signal_is(rst_bar, false);
    SC_THREAD(Q);
    sensitive << clk.pos();
    reset_signal_is(rst_bar, false);
  }

  void drive_link() {
    // The paired handshake is independent of Q's sample. Establish its
    // drive before the edge so both threads see the same settled value.
    link = (g.rdy && g.vld) ? pending.read() : retained.read();
  }

  void P() {
    c.vld = false;
    c.dat = 0;
    g.reset_pop();
    retained = 99;            // L
    a = 0; k = 0; pending = 0; new_cfg = 0;
    wait();
    wait();                   // Initial wait. Capture the old configuration.
    const word_t input = v.read(), old_cfg = cfg.read();
    a = input;
    k = old_cfg;
    const word_t y = word_t(input + old_cfg);
    pending.write(word_t(y+1));
    pending.write(y);         // Both Writes have successor g. The last wins.
    c.dat = y;
    c.vld = true;
    do { wait(); } while (!c.rdy);
    c.vld = false;
    g.sync_read();
    retained = pending.read();
    new_cfg = cfg.read();     // P's sample at g.
  }

  void Q() {
    c.rdy = false;
    g.reset_push();
    initial_read = 0; message = 0; at_g = 0; at_h = 0;
    finished = false;
    wait();
    wait();
    initial_read = link.read();
    if (message_stall) wait(message_stall);
    c.rdy = true;
    do { wait(); } while (!c.vld);
    message = c.dat.read();
    c.rdy = false;
    if (sync_stall) wait(sync_stall);
    g.sync_write();
    at_g = link.read();
    wait();                   // Unary wait h. No new Write intervenes.
    at_h = link.read();
    finished = true;
  }
};
