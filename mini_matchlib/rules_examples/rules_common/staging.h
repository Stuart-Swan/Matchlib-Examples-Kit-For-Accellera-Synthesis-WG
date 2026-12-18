#pragma once
#include "edge_fifo.h"

// One independent Q.CT.InputStaging path downstream of an ordinary FIFO.
// Move old words by at most one step. A departing word can be replaced.
// LowNibble selects the first computation of the independent triple.
template<int M, bool LowNibble=false>
struct stages : sc_module {
  static_assert(M>0, "at least one registered position");
  sc_in<bool> SC_NAMED(clk);
  sc_in<bool> SC_NAMED(rst_bar);
  msg_in<word_t> SC_NAMED(head);
  msg_out<word_t> SC_NAMED(tail);
  sc_signal<bool> full[M], load[M];
  sc_signal<word_t> data[M];

  SC_HAS_PROCESS(stages);
  explicit stages(sc_module_name name) : sc_module(name) {
#ifndef __SYNTHESIS__
    head.enable_port_access();
    tail.enable_port_access();
#endif
    SC_METHOD(select);
    sensitive << rst_bar << head.vld << tail.rdy << data[M-1];
    for (int i=0; i<M; ++i) sensitive << full[i];
    SC_THREAD(update);
    sensitive << clk.pos();
    reset_signal_is(rst_bar,false);
  }

  static word_t transform(word_t x) {
    return LowNibble ? word_t(x & 15) : x;
  }

  void select() {
    tail.vld = full[M-1].read();
    tail.dat = data[M-1].read();
    bool leaves = full[M-1] && tail.rdy;
    for (int i=M-1; i>=0; --i) {
      const bool room = !full[i] || leaves;
      if (i==0) head.rdy = rst_bar && room;
      const bool offered = i==0 ? head.vld.read() : full[i-1].read();
      leaves = rst_bar && room && offered;
      load[i] = leaves;
    }
  }

  void update() {
    for (int i=0; i<M; ++i) { full[i] = false; data[i] = 0; }
    wait();
    while (true) {
      for (int i=0; i<M; ++i) {
        const bool leaves = i==M-1 ? (full[i] && tail.rdy) : load[i+1].read();
        if (load[i]) {
          data[i] = i==0 ? transform(head.dat.read()) : data[i-1].read();
          full[i] = true;
        } else if (leaves) full[i] = false;
      }
      wait();
    }
  }
};
