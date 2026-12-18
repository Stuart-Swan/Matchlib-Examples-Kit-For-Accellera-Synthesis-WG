#pragma once
#include "../rules_common/edge_fifo.h"

// One blocking rendezvous followed by a prepared paired barrier.
// The combinational observation is independent of both handshakes.
struct dut : sc_module {
  sc_in<bool> SC_NAMED(clk), SC_NAMED(rst_bar), SC_NAMED(restart);
  sc_in<word_t> SC_NAMED(x);
  msg_out<word_t> SC_NAMED(send);
  sync_in<> SC_NAMED(barrier);
  sc_signal<word_t> SC_NAMED(comb);
  sc_signal<bool> SC_NAMED(held);

  SC_CTOR(dut) {
#ifndef __SYNTHESIS__
    send.enable_port_access();
#endif
    SC_METHOD(derive); sensitive << x;
    SC_METHOD(offer); sensitive << send.rdy << send.vld << held;
    SC_THREAD(run); sensitive << clk.pos(); reset_signal_is(rst_bar,false);
  }

  void derive() { comb = x.read()+1; }
  void offer() {
    barrier.rdy = held.read() || (send.vld.read() && send.rdy.read());
  }

  void run() {
    send.vld = false; send.dat = 0; held = false;
    wait();
    send.vld = true; send.dat = 42;
    while (true) {
      wait();
      // Commit from the old pins. Apply the ending-epoch reset last.
      if (send.vld.read() && send.rdy.read()) send.vld = false;
      held = barrier.rdy.read() && !barrier.vld.read();
      if (restart.read()) {
        send.vld = false; send.dat = 0; held = false;
      }
    }
  }
};
