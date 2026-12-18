#pragma once
#include "../rules_common/attempt.h"

// One poll per interval. The clocked controller samples an attempt and
// closes its unary interval on the same edge. The next issue belongs to
// the next edge, even when ready stays high across the boundary.
struct dut : sc_module {
  sc_in<bool> SC_NAMED(clk), SC_NAMED(rst_bar);
  msg_in<word_t> SC_NAMED(in1);
  msg_out<word_t> SC_NAMED(heartbeat);
  sc_signal<unsigned> SC_NAMED(owner), SC_NAMED(decided), SC_NAMED(closed);
  sc_signal<bool> SC_NAMED(hit);

  SC_CTOR(dut) {
#ifndef __SYNTHESIS__
    in1.enable_port_access();
    heartbeat.enable_port_access();
#endif
    SC_THREAD(retry); sensitive << clk.pos(); reset_signal_is(rst_bar,false);
    SC_THREAD(other); sensitive << clk.pos(); reset_signal_is(rst_bar,false);
  }

  void retry() {
    in1.rdy = false;
    owner = 0; decided = 0; closed = 0; hit = false;
    wait();
    for (unsigned id=1; ; ++id) {
      owner = id;
      in1.rdy = true;
      wait();
      const bool success = in1.vld.read();
      in1.rdy = false;
      hit = success;
      decided = id;
      closed = id;
      if (success) return;
    }
  }

  void other() {
#ifdef __SYNTHESIS__
    heartbeat.reset_push();
#else
    heartbeat.vld = false; heartbeat.dat = 0;
#endif
    wait(); wait();
    for (unsigned v=1; v<=3; ++v) {
      send_word(heartbeat,word_t(v),true);
      wait(2);
    }
  }
};
