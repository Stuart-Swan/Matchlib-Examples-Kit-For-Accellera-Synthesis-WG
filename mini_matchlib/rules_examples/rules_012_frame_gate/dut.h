#pragma once
#include "../rules_common/edge_fifo.h"

// Q.1(e) and BF3. Each route gets its own one-word bank.
// Only the second is allocated exclusively to the next frame.
struct dut : sc_module {
  sc_in<bool> SC_NAMED(clk);
  sc_in<bool> SC_NAMED(rst_bar);
  sc_in<bool> SC_NAMED(select_next);
  msg_in<word_t> SC_NAMED(pixel);
  sync_in<> SC_NAMED(frame);
  sc_signal<bool> SC_NAMED(reached);
  sc_signal<bool> SC_NAMED(opened);
  sc_signal<bool> SC_NAMED(now_term);
  sc_signal<bool> SC_NAMED(next_term);
  sc_signal<bool> SC_NAMED(now_full);
  sc_signal<bool> SC_NAMED(next_full);
  sc_signal<word_t> SC_NAMED(now_word);
  sc_signal<word_t> SC_NAMED(next_word);
  sc_signal<word_t> SC_NAMED(drained);

  SC_CTOR(dut) {
#ifndef __SYNTHESIS__
    pixel.enable_port_access();
#endif
    SC_METHOD(decode);
    sensitive << rst_bar << select_next << now_full << next_full << opened;
    SC_THREAD(controller);
    sensitive << clk.pos();
    reset_signal_is(rst_bar, false);
    SC_THREAD(store);
    sensitive << clk.pos();
    reset_signal_is(rst_bar, false);
  }

  void decode() {
    const bool current = rst_bar && !select_next && !now_full;
    const bool future = rst_bar && select_next && opened && !next_full;
    now_term = current;
    next_term = future;
    pixel.rdy = current || future;
  }

  void controller() {
    frame.reset_pop();
    reached = false;
    opened = false;
    wait();
    wait(3);
    reached = true;     // First pending sample is 4.
    wait(2);            // Preparation delay before first offer.
    frame.sync();
    opened = true;      // Visible only after the committing sample.
  }

  void store() {
    now_full = false; next_full = false;
    now_word = 0; next_word = 0; drained = 0;
    wait();
    while (true) {
      if (now_full) {
        drained = now_word.read();   // One-edge service of current work.
        now_full = false;
      }
      if (pixel.vld && now_term) {
        now_word = pixel.dat.read();
        now_full = true;
      }
      if (pixel.vld && next_term) {
        next_word = pixel.dat.read();
        next_full = true;
      }
      wait();
    }
  }
};
