#pragma once
#include "../rules_common/edge_fifo.h"

enum policy { rotating, bounded, fixed };

// Appendix N. Both service requests are standing requests. High can
// keep winning. An external resource qualifies only the low request.
struct dut : sc_module {
  sc_in<bool> SC_NAMED(clk), SC_NAMED(rst_bar), SC_NAMED(resource);
  msg_in<word_t> SC_NAMED(hi), SC_NAMED(lo);
  sc_signal<unsigned> SC_NAMED(streak), SC_NAMED(low_count), SC_NAMED(high_count);
  sc_signal<word_t> SC_NAMED(taken);
  sc_signal<bool> SC_NAMED(eligible), SC_NAMED(grant_low);
  const policy kind;

  SC_HAS_PROCESS(dut);
  dut(sc_module_name name,policy k) : sc_module(name),kind(k) {
#ifndef __SYNTHESIS__
    hi.enable_port_access(); lo.enable_port_access();
#endif
    SC_METHOD(grant); sensitive << rst_bar << hi.vld << lo.vld << resource << streak;
    SC_THREAD(accept); sensitive << clk.pos(); reset_signal_is(rst_bar,false);
  }

  void grant() {
    const bool h = rst_bar.read() && hi.vld.read();
    const bool l = rst_bar.read() && lo.vld.read() && resource.read();
    eligible = l;
    const bool turn = (kind==rotating && streak.read()>=1) ||
                      (kind==bounded && streak.read()>=2);
    const bool choose = l && (!h || turn);
    grant_low = choose;
    lo.rdy = choose;
    hi.rdy = h && !choose;
  }

  void accept() {
    streak = 0; high_count = 0; low_count = 0; taken = 0;
    wait();
    while (true) {
      if (lo.vld.read() && lo.rdy.read()) {
        low_count = low_count.read()+1;
        taken = lo.dat.read();
        streak = 0;
      } else if (hi.vld.read() && hi.rdy.read()) {
        high_count = high_count.read()+1;
        taken = hi.dat.read();
        // One high grant hands the next contested turn to low in
        // rotation. The bounded policy allows two while low is eligible.
        if (kind==rotating) streak = 1;
        if (kind==bounded) streak = eligible.read() ? streak.read()+1 : 0;
      }
      wait();
    }
  }
};
