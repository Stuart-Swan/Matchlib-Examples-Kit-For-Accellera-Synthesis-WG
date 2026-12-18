#pragma once
#include "../rules_common/edge_fifo.h"

// Appendix J "Reset disposal and projected properties". A closed island
// owns both stages and the two-entry ingress. Payloads 0..8 identify words.
struct dut : sc_module {
  sc_in<bool> SC_NAMED(clk), SC_NAMED(rst_bar), SC_NAMED(reset);
  msg_in<word_t> SC_NAMED(admit);
  msg_out<word_t> SC_NAMED(retire);
  sc_signal<unsigned> SC_NAMED(used);
  sc_signal<word_t> q[2];
  sc_signal<bool> SC_NAMED(av), SC_NAMED(bv), SC_NAMED(move), SC_NAMED(capture);
  sc_signal<word_t> SC_NAMED(a), SC_NAMED(b);
  sc_signal<bool> SC_NAMED(hold), SC_NAMED(start);
  // Audit taps only. -1 denotes an unoccupied location at disposal.
  sc_signal<int> discarded[4];
  const bool transfer_first;

  SC_HAS_PROCESS(dut);
  dut(sc_module_name name, bool first) : sc_module(name), transfer_first(first) {
#ifndef __SYNTHESIS__
    admit.enable_port_access(); retire.enable_port_access();
#endif
    SC_METHOD(select);
    sensitive << rst_bar << reset << hold << used << av << bv << b << retire.rdy;
    SC_THREAD(update);
    sensitive << clk.pos();
    reset_signal_is(rst_bar,false);
  }

  void select() {
    const bool active=rst_bar && !hold && (!reset || transfer_first);
    const bool pop=active && bv && retire.rdy;
    const bool shift=active && av && (!bv || pop);
    admit.rdy=active && used.read()<2;          // E4 old-space test
    retire.vld=active && bv;
    retire.dat=b.read();
    move=shift;
    capture=active && used.read()!=0 && (!av || shift);
  }

  void update() {
    used=0; av=false; bv=false; a=0; b=0; hold=false; start=false;
    q[0]=0; q[1]=0;
    for (auto& s:discarded) s=-1;
    wait();
    while (true) {
      wait();
      // Prepare the full old-source packet before applying reset.
      unsigned n=used.read();
      word_t next[2]={q[0].read(),q[1].read()};
      const bool vb=move || (bv && !(retire.vld && retire.rdy));
      const bool va=capture || (av && !move);
      const word_t nb=move ? a.read() : b.read();
      const word_t na=capture ? q[0].read() : a.read();
      if (capture) { next[0]=next[1]; --n; }
      if (admit.vld && admit.rdy) next[n++]=admit.dat.read();

      start=hold && !reset;
      if (reset && !hold) {
        discarded[0]=vb ? nb.to_int() : -1;
        discarded[1]=va ? na.to_int() : -1;
        discarded[2]=n>0 ? next[0].to_int() : -1;
        discarded[3]=n>1 ? next[1].to_int() : -1;
      }
      hold=reset.read();
      if (reset || hold) {
        used=0; av=false; bv=false;    // Stale bits have no valid owner.
      } else {
        used=n; q[0]=next[0]; q[1]=next[1];
        av=va; bv=vb; a=na; b=nb;
      }
    }
  }
};
