#pragma once
#include "../rules_common/edge_fifo.h"

// S.5. An implementation model with one internal scheduling choice.
// The harness enumerates both branches of the same transition relation.
// The choice is sampled only after the input has been received.
struct dut : sc_module {
  sc_in<bool> SC_NAMED(clk), SC_NAMED(rst_bar);
  msg_in<word_t> SC_NAMED(in1);
  msg_out<word_t> SC_NAMED(data), SC_NAMED(mark);
  sc_signal<bool> SC_NAMED(delayed);
  sc_signal<word_t> SC_NAMED(saved);
  using resolution = bool (*)();
  const resolution choose_delay;

  SC_HAS_PROCESS(dut);
  dut(sc_module_name name,resolution choice) : sc_module(name),choose_delay(choice) {
    SC_THREAD(copy); sensitive << clk.pos(); reset_signal_is(rst_bar,false);
    SC_THREAD(marker); sensitive << clk.pos(); reset_signal_is(rst_bar,false);
  }

  void copy() {
    in1.reset_pop(); data.reset_push();
    saved = 0; delayed = false;
    wait();
    const word_t x = in1.pop();
    saved = x;
    const bool defer = choose_delay();
    delayed = defer;
    if (defer) wait();       // Delay before Issue. Never withhold a handshake.
    data.push(x);
  }

  void marker() {
    mark.reset_push();
    wait(); wait();
    mark.push(7);
  }
};
