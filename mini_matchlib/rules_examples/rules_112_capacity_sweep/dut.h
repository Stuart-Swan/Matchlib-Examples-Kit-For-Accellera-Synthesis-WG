#pragma once
#include "../rules_common/edge_fifo.h"

// Four committed sends before the first receive. The sender uses the
// wire handshake in every trial to keep output buffering out of the sweep.
struct station : sc_module {
  sc_in<bool> SC_NAMED(clk), SC_NAMED(rst_bar);
  msg_out<word_t> SC_NAMED(tx);
  msg_in<word_t> SC_NAMED(rx);
  sc_signal<unsigned> SC_NAMED(sent), SC_NAMED(reads);
  sc_signal<word_t> SC_NAMED(last);
  const unsigned base;
  const bool native;

  SC_HAS_PROCESS(station);
  station(sc_module_name name,unsigned first,bool api)
    : sc_module(name),base(first),native(api) {
#ifndef __SYNTHESIS__
    tx.enable_port_access();
    if (!native) rx.enable_port_access();
#endif
    SC_THREAD(run); sensitive << clk.pos(); reset_signal_is(rst_bar,false);
  }

  void run() {
    sent=0; reads=0; last=0; tx.dat=0; tx.vld=false;
    if (native) rx.reset_pop(); else rx.rdy=false;
    wait();
    for (unsigned k=0;k<4;++k) {
      tx.dat=base+k; tx.vld=true;
      do { wait(); } while (!tx.rdy.read());
      sent=k+1;
    }
    tx.vld=false;
    for (unsigned k=0;k<4;++k) {
      if (native) last=rx.pop();
      else {
        rx.rdy=true;
        do { wait(); } while (!rx.vld.read());
        last=rx.dat.read(); rx.rdy=false;
      }
      reads=k+1;
    }
  }
};
