#pragma once
#include "../rules_common/edge_fifo.h"

// Two iterations, with first and last blocking Pushes at offsets 0 and 2.
// The sink contract is always-ready. All assignments in one launch window
// update together. A proposed schedule may lack a legal pin realization.
struct dut : sc_module {
  sc_in<bool> SC_NAMED(clk), SC_NAMED(rst_bar);
  msg_out<word_t> SC_NAMED(a), SC_NAMED(b);
  sc_signal<unsigned> SC_NAMED(claims);
  const unsigned ii;
  const bool scalar;

  SC_HAS_PROCESS(dut);
  dut(sc_module_name name,unsigned interval,bool shared)
    : sc_module(name),ii(interval),scalar(shared) {
#ifndef __SYNTHESIS__
    a.enable_port_access(); b.enable_port_access();
#endif
    SC_THREAD(run); sensitive << clk.pos(); reset_signal_is(rst_bar,false);
  }

  void run() {
    a.vld = false; b.vld = false; a.dat = 0; b.dat = 0; claims = 0;
    wait();
    for (unsigned t=0; ; ++t) {
      unsigned mask = 0, left = 0, right = 0;
      for (unsigned j=0; j<2; ++j) {
        for (unsigned k=0; k<2; ++k) {
          if (t!=j*ii+2*k) continue;
          mask |= 1u<<(2*j+k);
          const unsigned payload = 10*(j+1)+k;
          // Lower ordinal wins any collision. Never invent a second
          // handshake on the same scalar port.
          if (scalar || k==0) {
            if (!left) left = payload;
          } else right = payload;
        }
      }
      claims = mask;
      a.vld = left!=0; a.dat = left;
      b.vld = right!=0; b.dat = right;
      wait();
    }
  }
};
