#pragma once
#include "../rules_common/edge_fifo.h"

// One FIFO, one writer. The second Push's descriptor is ready after x.
// Its first assertion is scheduled separately in each fixture.
struct dut : sc_module {
  sc_in<bool> SC_NAMED(clk), SC_NAMED(rst_bar);
  msg_out<word_t> SC_NAMED(put);
  sc_signal<bool> SC_NAMED(reached_y);
  const unsigned delay;

  SC_HAS_PROCESS(dut);
  dut(sc_module_name name,unsigned gap) : sc_module(name),delay(gap) {
#ifndef __SYNTHESIS__
    put.enable_port_access();
#endif
    SC_THREAD(run); sensitive << clk.pos(); reset_signal_is(rst_bar,false);
  }

  void send(unsigned value) {
    put.dat = value; put.vld = true;
    do { wait(); } while (!put.rdy.read());
    put.vld = false;
  }

  void run() {
    put.vld = false; put.dat = 0; reached_y = false;
    wait();
    send(17);
    reached_y = true;
    wait(delay);
    send(23);
    reached_y = false;
  }
};
