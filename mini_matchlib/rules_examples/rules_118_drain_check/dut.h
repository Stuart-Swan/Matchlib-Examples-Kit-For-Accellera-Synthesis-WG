#pragma once
#include "../rules_common/edge_fifo.h"

// Accept one job, acknowledge it, finish a deferred write, then wait
// for another job. The local register is part of the drain inventory.
struct dut : sc_module {
  sc_in<bool> SC_NAMED(clk), SC_NAMED(rst_bar);
  msg_in<word_t> SC_NAMED(job);
  msg_out<word_t> SC_NAMED(ack), SC_NAMED(effect);
  sc_signal<bool> SC_NAMED(active), SC_NAMED(waiting);
  sc_signal<word_t> SC_NAMED(saved);
  const bool wrong;

  SC_HAS_PROCESS(dut);
  dut(sc_module_name name,bool corrupt) : sc_module(name),wrong(corrupt) {
#ifndef __SYNTHESIS__
    ack.enable_port_access(); effect.enable_port_access();
#endif
    SC_THREAD(run); sensitive << clk.pos(); reset_signal_is(rst_bar,false);
  }

  void run() {
    job.reset_pop(); ack.vld=false; ack.dat=0; effect.vld=false; effect.dat=0;
    active=false; saved=0; waiting=false;
    wait();
    while (true) {
      waiting=true;
      const word_t x=job.pop();
      waiting=false; active=true; saved=x;
      ack.dat=wrong ? 0 : x.to_uint(); ack.vld=true;
      do { wait(); } while (!ack.rdy.read());
      ack.vld=false;
      wait(2);
      effect.dat=saved.read()+64; effect.vld=true;
      do { wait(); } while (!effect.rdy.read());
      effect.vld=false; active=false;
    }
  }
};
