#pragma once
#include "../rules_common/staging.h"

// Appendix Q, alternating U0 and U1. The only writer of a slot is
// its reserved pair. The output selects the oldest undelivered result.
struct dut : sc_module {
  sc_in<bool> SC_NAMED(clk), SC_NAMED(rst_bar);
  msg_in<word_t> SC_NAMED(a), SC_NAMED(b);
  msg_out<word_t> SC_NAMED(out);
  sc_signal<unsigned> SC_NAMED(request), SC_NAMED(next_out);
  sc_signal<unsigned> owner[2];
  sc_signal<word_t> data[2];

  SC_CTOR(dut) {
#ifndef __SYNTHESIS__
    a.enable_port_access(); b.enable_port_access(); out.enable_port_access();
#endif
    SC_METHOD(drive);
    sensitive << request << next_out << a.vld << b.vld
              << owner[0] << owner[1] << data[0] << data[1];
    SC_THREAD(run); sensitive << clk.pos(); reset_signal_is(rst_bar,false);
  }

  void drive() {
    a.rdy = request.read()!=0 && b.vld.read();
    b.rdy = request.read()!=0 && a.vld.read();
    const unsigned slot = next_out.read()%2;
    out.vld = owner[slot].read()!=0;
    out.dat = data[slot].read();
  }

  void run() {
    for (unsigned s=0; s<2; ++s) { owner[s] = 0; data[s] = 0; }
    request = 0; next_out = 0;
    wait();
    unsigned made=0, sent=0;
    request = 1;                            // Reserve U0 before either arrival.
    while (true) {
      wait();
      if (out.vld.read() && out.rdy.read()) {
        owner[sent%2] = 0;
        ++sent; next_out = sent;
      }
      if (a.vld.read() && a.rdy.read() && b.vld.read() && b.rdy.read()) {
        data[made%2] = word_t(a.dat.read()+b.dat.read());
        owner[made%2] = made+1;             // Nonzero IDs are one-based.
        ++made;
      }
      // Decide the request for the NEXT window from the completed
      // update. A pending input pair keeps its original reservation.
#ifdef __SYNTHESIS__
      const bool free_slot = made==sent;    // Serial witness discipline.
#else
      const bool free_slot = made-sent<2;   // Distinct, free alternating slot.
#endif
      request = made<6 && free_slot ? made+1 : 0;
    }
  }
};
