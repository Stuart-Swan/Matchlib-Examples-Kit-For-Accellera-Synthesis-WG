#pragma once
#include "../rules_common/edge_fifo.h"

// Two independent blocking Pushes, then a paired sync and one more Push.
// Use the actual pins so the eager schedule is a design choice.
struct dut : sc_module {
  sc_in<bool> SC_NAMED(clk), SC_NAMED(rst_bar);
  msg_out<word_t> SC_NAMED(q1), SC_NAMED(q2), SC_NAMED(next);
  sync_in<> SC_NAMED(fence);
  sc_signal<bool> SC_NAMED(return1), SC_NAMED(return2), SC_NAMED(closed);

  SC_CTOR(dut) {
#ifndef __SYNTHESIS__
    q1.enable_port_access(); q2.enable_port_access(); next.enable_port_access();
#endif
    SC_METHOD(offer);
    sensitive << return1 << return2 << closed << q1.vld << q1.rdy << q2.vld << q2.rdy;
    SC_THREAD(run); sensitive << clk.pos(); reset_signal_is(rst_bar,false);
  }

  void offer() {
    const bool a=return1.read() || (q1.vld.read() && q1.rdy.read());
    const bool b=return2.read() || (q2.vld.read() && q2.rdy.read());
    fence.rdy=!closed.read() && a && b;
  }

  void run() {
    q1.vld=false; q2.vld=false; next.vld=false;
    q1.dat=0; q2.dat=0; next.dat=0;
    return1=false; return2=false; closed=false;
    wait(); wait(3);
    q1.dat=11; q2.dat=22; next.dat=33;
    q1.vld=true;
#ifndef __SYNTHESIS__
    q2.vld=true;                          // Both issued in the edge-4 window.
#endif
    while (true) {
      wait();
      if (q1.vld.read() && q1.rdy.read()) {
        q1.vld=false; return1=true;
#ifdef __SYNTHESIS__
        q2.vld=true;                      // Serial control after q1 returns.
#endif
      }
      if (q2.vld.read() && q2.rdy.read()) { q2.vld=false; return2=true; }
      if (fence.vld.read() && fence.rdy.read()) { closed=true; next.vld=true; }
      if (next.vld.read() && next.rdy.read()) next.vld=false;
    }
  }
};
