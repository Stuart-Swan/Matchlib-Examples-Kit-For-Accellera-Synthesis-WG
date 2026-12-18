#pragma once
#include "../rules_common/attempt.h"

// Appendix R.6. The paired synchronization joins two distinct owners.
// The peer either writes an independent FIFO or consumes P's word.
struct dut : sc_module {
  sc_in<bool> SC_NAMED(clk), SC_NAMED(rst_bar);
  msg_out<word_t> SC_NAMED(first), SC_NAMED(other);
  msg_in<word_t> SC_NAMED(back);
  sync_out<> SC_NAMED(left);
  sync_in<> SC_NAMED(right);
  sc_signal<bool> SC_NAMED(p_ok), SC_NAMED(t_ok);
  sc_signal<bool> SC_NAMED(left_done), SC_NAMED(right_done);
  const bool p_block, t_block, consume;

  SC_HAS_PROCESS(dut);
  dut(sc_module_name name, bool pb, bool tb, bool same)
    : sc_module(name), p_block(pb), t_block(tb), consume(same) {
#ifndef __SYNTHESIS__
    first.enable_port_access(); other.enable_port_access(); back.enable_port_access();
#endif
    SC_THREAD(sender);
    sensitive << clk.pos();
    reset_signal_is(rst_bar,false);
    SC_THREAD(peer);
    sensitive << clk.pos();
    reset_signal_is(rst_bar,false);
  }

  void sender() {
    first.vld=false; first.dat=0;
    left.reset_push(); left_done=false; p_ok=false;
    wait();
    p_ok=send_word(first, 0x31, p_block);
    left.sync();           // Hold the first endpoint until the peer is ready.
    left_done=true;
  }

  void peer() {
    other.vld=false; other.dat=0; back.rdy=false;
    right.reset_pop(); right_done=false; t_ok=false;
    wait();
    wait(2);
    right.sync();
    right_done=true;
    if (consume) {
      word_t word=0;
#ifdef __SYNTHESIS__
      word=back.pop();
#else
      back.rdy=true;
      do { wait(); } while (!back.vld.read());
      word=back.dat.read(); back.rdy=false;
#endif
      t_ok=(word==0x31);
    } else {
      t_ok=send_word(other, 0x52, t_block);
    }
  }
};
