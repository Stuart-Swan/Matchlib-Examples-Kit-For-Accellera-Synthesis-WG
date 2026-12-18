#pragma once
#include "../rules_common/edge_fifo.h"

// O2. Both endpoint directions have the same process owner. Keep
// separate per-direction records even when both complete together.
enum plan { calls, overlap, serial_pins, lose_pop };

struct dut : sc_module {
  sc_in<bool> SC_NAMED(clk), SC_NAMED(rst_bar);
  msg_out<word_t> SC_NAMED(tx);
  msg_in<word_t> SC_NAMED(rx);
  sc_signal<unsigned> SC_NAMED(writes), SC_NAMED(reads);
  sc_signal<word_t> SC_NAMED(first), SC_NAMED(second);
  const plan schedule;

  SC_HAS_PROCESS(dut);
  dut(sc_module_name name,plan p) : sc_module(name),schedule(p) {
    if (p==calls) {
      SC_THREAD(native); sensitive << clk.pos(); reset_signal_is(rst_bar,false);
    } else {
#ifndef __SYNTHESIS__
      tx.enable_port_access(); rx.enable_port_access();
#endif
      SC_THREAD(pins); sensitive << clk.pos(); reset_signal_is(rst_bar,false);
    }
  }

  void native() {
    tx.reset_push(); rx.reset_pop(); writes=0; reads=0; first=0; second=0;
    wait();
    tx.push(17); writes=1; tx.push(34); writes=2;
    first=rx.pop(); reads=1; second=rx.pop(); reads=2;
  }

  void pins() {
    tx.vld=false; tx.dat=0; rx.rdy=false;
    writes=0; reads=0; first=0; second=0;
    wait();
    unsigned w=0, r=0;
    while (w<2 || r<2) {
      tx.vld=w<2; tx.dat=w==0 ? 17 : 34;
      rx.rdy=r<2 && (w==2 || (w==1 && schedule!=serial_pins));
      wait();
      const bool put=tx.vld.read() && tx.rdy.read();
      const bool get=rx.vld.read() && rx.rdy.read();
      if (put) writes=++w;
      if (get && !(put && schedule==lose_pop)) {
        if (!r) first=rx.dat.read(); else second=rx.dat.read();
        reads=++r;
      }
    }
    tx.vld=false; rx.rdy=false;
  }
};
