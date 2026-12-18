#pragma once
#include "../rules_common/edge_fifo.h"

// The same two Pushes feed every trial. Only the capacity and reader
// change. A completion witness is never an input to this controller.
struct dut : sc_module {
  sc_in<bool> SC_NAMED(clk), SC_NAMED(rst_bar);
  msg_out<word_t> SC_NAMED(out);
  msg_in<word_t> SC_NAMED(in1);
  sc_signal<unsigned> SC_NAMED(returned);
  sc_signal<word_t> SC_NAMED(value);
  const int read_at;    // 0 selects the library reader

  SC_HAS_PROCESS(dut);
  dut(sc_module_name name,int start) : sc_module(name), read_at(start) {
#ifndef __SYNTHESIS__
    if (read_at) in1.enable_port_access();
#endif
    SC_THREAD(writer);
    sensitive << clk.pos();
    reset_signal_is(rst_bar,false);
    SC_THREAD(reader);
    sensitive << clk.pos();
    reset_signal_is(rst_bar,false);
  }

  void writer() {
    out.reset_push();
    wait();
    out.push(0x61);
    out.push(0x62);
  }

  void reader() {
    returned=0; value=0;
    if (read_at) {
      in1.rdy=false;
      wait();
      wait(read_at-1);
      in1.rdy=true;
      for (unsigned i=1; i<=2; ++i) {
        do { wait(); } while (!in1.vld.read());
        value=in1.dat.read();
        returned=i;
      }
      in1.rdy=false;
    } else {
      in1.reset_pop();
      wait();
      wait(3);                      // First call at edge 3.
      value=in1.pop(); returned=1;
      value=in1.pop(); returned=2;
    }
  }
};
