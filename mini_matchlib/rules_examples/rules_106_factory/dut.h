#pragma once
#include "../rules_common/edge_fifo.h"

// Appendix A. Person 1 calls Push for a seat and a back per chair.
// No storage in the link. Overlapped calls can complete independently.
struct factory : sc_module {
  sc_in<bool> SC_NAMED(clk), SC_NAMED(rst_bar);
  msg_out<word_t> SC_NAMED(seat), SC_NAMED(back);
  sc_signal<unsigned> SC_NAMED(seat_calls), SC_NAMED(back_calls);
  sc_signal<bool> SC_NAMED(done);
  const bool parallel;

  SC_HAS_PROCESS(factory);
  factory(sc_module_name name,bool both) : sc_module(name),parallel(both) {
#ifndef __SYNTHESIS__
    seat.enable_port_access(); back.enable_port_access();
#endif
    SC_THREAD(sender); sensitive << clk.pos(); reset_signal_is(rst_bar,false);
  }

  void sender() {
    seat.vld=false; seat.dat=0; back.vld=false; back.dat=0;
    seat_calls=0; back_calls=0; done=false;
    wait();
    for (unsigned id=1;id<=2;++id) {
      seat.dat=0x10+id; seat.vld=true; seat_calls=id;
      if (!parallel) {
        do { wait(); } while (!seat.rdy.read());
        seat.vld=false;
      }
      back.dat=0x20+id; back.vld=true; back_calls=id;
      bool s=!parallel, b=false;
      do {
        wait();
        if (!s && seat.rdy.read()) { s=true; seat.vld=false; }
        if (!b && back.rdy.read()) { b=true; back.vld=false; }
      } while (!s || !b);
    }
    done=true;
  }
};
