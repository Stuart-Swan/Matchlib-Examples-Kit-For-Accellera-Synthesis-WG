#pragma once
#include "../rules_common/edge_fifo.h"

// Guide section 3, two L1 histories for the same full destination.
// A and B are independent. Pins expose the overlapping requests explicitly.
struct dut : sc_module {
  sc_in<bool> SC_NAMED(clk), SC_NAMED(rst_bar);
  msg_out<word_t> SC_NAMED(a), SC_NAMED(b);
  sc_signal<bool> SC_NAMED(reached), SC_NAMED(success);
  sc_signal<bool> SC_NAMED(front), SC_NAMED(blocked), SC_NAMED(wrong);
  const bool with_poll;

  SC_HAS_PROCESS(dut);
  dut(sc_module_name name,bool poll) : sc_module(name),with_poll(poll) {
#ifndef __SYNTHESIS__
    a.enable_port_access(); b.enable_port_access();
#endif
    SC_THREAD(issue); sensitive << clk.pos(); reset_signal_is(rst_bar,false);
    SC_METHOD(classify); sensitive << reached << a.vld << a.rdy << b.vld;
  }

  void issue() {
    a.vld = false; a.dat = 0; b.vld = false; b.dat = 0;
    reached = false; success = false;
    wait();
    a.vld = true; a.dat = 17;                 // Set up the full FIFO.
    do { wait(); } while (!a.rdy.read());
    a.vld = false;
    if (with_poll) {
      b.dat = 23; b.vld = true;             // q0 first, one decision edge
      wait(SC_ZERO_TIME);                   // ordered cuts within this L1
    }
    reached = true; a.dat = 42;             // q1 needs no result from q0
    if (!with_poll) wait();                 // legally defer q1 one window
    a.vld = true;
    do {
      wait();
      if (b.vld.read()) {
        success = b.rdy.read();
        b.vld = false;
      }
    } while (!a.rdy.read());
    reached = false; a.vld = false;
  }

  void classify() {
    // q1 is the sole possible pending blocking item. A live poll has
    // no item yet. Its successful transfer creates a realized item.
    const bool pending = reached.read() && a.vld.read();
    front = pending;
    blocked = pending && !a.rdy.read();
    // Negative control. Minimize unfinished calls, then drop the poll.
    wrong = reached.read() && !b.vld.read() && !a.rdy.read();
  }
};
