#pragma once
#include "../rules_common/edge_fifo.h"

// One resource. The service mode is a total, single-valued environment
// input. There is one request from each side, held until serviced.
struct dut : sc_module {
  sc_in<bool> SC_NAMED(clk), SC_NAMED(rst_bar), SC_NAMED(mode_b);
  msg_in<word_t> SC_NAMED(a), SC_NAMED(b);
  msg_out<word_t> SC_NAMED(result);
  sc_signal<bool> SC_NAMED(got_a), SC_NAMED(got_b);

  SC_CTOR(dut) {
#ifndef __SYNTHESIS__
    a.enable_port_access(); b.enable_port_access();
#endif
    SC_METHOD(select); sensitive << mode_b << got_a << got_b << rst_bar;
    SC_THREAD(run); sensitive << clk.pos(); reset_signal_is(rst_bar,false);
  }
  void select() {
    a.rdy=rst_bar.read() && !mode_b.read() && !got_a.read();
    b.rdy=rst_bar.read() &&  mode_b.read() && !got_b.read();
  }
  void run() {
    result.reset_push(); got_a=false; got_b=false;
    wait();
    unsigned count=0, sum=0;
    while (count<2) {
      wait();
      if (a.vld.read() && a.rdy.read()) { got_a=true; sum+=a.dat.read().to_uint(); ++count; }
      if (b.vld.read() && b.rdy.read()) { got_b=true; sum+=b.dat.read().to_uint(); ++count; }
    }
    result.push(sum);
  }
};
