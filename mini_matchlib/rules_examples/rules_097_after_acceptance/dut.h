#pragma once
#include "../rules_common/edge_fifo.h"

// Write both words before reporting acceptance. A separate controller
// supplies the service opportunity for the oldest word after the report.
struct dut : sc_module {
  sc_in<bool> SC_NAMED(clk), SC_NAMED(rst_bar), SC_NAMED(ended);
  msg_out<word_t> SC_NAMED(data), SC_NAMED(report);
  sc_out<bool> SC_NAMED(trigger);
  const bool expose;

  SC_HAS_PROCESS(dut);
  dut(sc_module_name name,bool create) : sc_module(name),expose(create) {
    SC_THREAD(produce); sensitive << clk.pos(); reset_signal_is(rst_bar,false);
    SC_THREAD(control); sensitive << clk.pos(); reset_signal_is(rst_bar,false);
  }

  void produce() {
    data.reset_push(); report.reset_push(); wait();
    data.push(10); data.push(11); report.push(99);
  }
  void control() {
    trigger=false; wait(); wait(4);
    if (ended.read() || !expose) return;
    trigger=true; wait(); trigger=false;
  }
};
