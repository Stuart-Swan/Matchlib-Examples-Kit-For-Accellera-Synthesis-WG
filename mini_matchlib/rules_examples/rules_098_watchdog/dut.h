#pragma once
#include "../rules_common/edge_fifo.h"

// No watchdog connection to this process. It must run independently
// of any decision to stop comparing a prefix.
struct dut : sc_module {
  sc_in<bool> SC_NAMED(clk), SC_NAMED(rst_bar);
  msg_in<word_t> SC_NAMED(request);
  msg_out<word_t> SC_NAMED(reply);

  SC_CTOR(dut) {
#ifndef __SYNTHESIS__
    reply.enable_port_access();
#endif
    SC_THREAD(run); sensitive << clk.pos(); reset_signal_is(rst_bar,false);
  }
  void run() {
    request.reset_pop(); reply.vld=false; reply.dat=0; wait();
    const word_t v=request.pop();
    reply.dat=v+1; reply.vld=true;
    do { wait(); } while (!reply.rdy.read());
    reply.vld=false;
  }
};
