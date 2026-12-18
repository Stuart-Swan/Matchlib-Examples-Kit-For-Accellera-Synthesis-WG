#pragma once
#include "../rules_common/edge_fifo.h"

// K.CT.LazySlack. The producer's optional credit is charged at admission
// and released only at terminal retirement. The FIFO sits between put
// and head. Only item 0 has a process-facing demand in this test.
struct dut : sc_module {
  sc_in<bool> SC_NAMED(clk), SC_NAMED(rst_bar), SC_NAMED(grant);
  msg_in<word_t> SC_NAMED(src), SC_NAMED(head);
  msg_out<word_t> SC_NAMED(put), SC_NAMED(out1);
  sc_signal<unsigned> SC_NAMED(inventory);
  sc_signal<bool> SC_NAMED(av), SC_NAMED(bv), SC_NAMED(shift);
  sc_signal<word_t> SC_NAMED(a), SC_NAMED(b);
  const bool two, mandatory, credit_one;

  SC_HAS_PROCESS(dut);
  dut(sc_module_name name,bool longer,bool forced,bool limited)
    : sc_module(name),two(longer),mandatory(forced),credit_one(limited) {
#ifndef __SYNTHESIS__
    src.enable_port_access(); put.enable_port_access();
    head.enable_port_access(); out1.enable_port_access();
#endif
    SC_METHOD(select);
    sensitive << rst_bar << inventory << src.vld << src.dat << put.rdy
              << av << bv << a << b << out1.rdy << grant;
    SC_THREAD(update);
    sensitive << clk.pos();
    reset_signal_is(rst_bar,false);
  }

  void select() {
    const bool credit=!credit_one || inventory.read()<1;
    src.rdy=credit && put.rdy;
    put.vld=credit && src.vld;
    put.dat=src.dat.read();
    head.rdy=rst_bar && !av && (mandatory || (out1.rdy && !bv));
    shift=two && av && !bv && out1.rdy;
    out1.vld=grant && (two ? bv.read() : av.read());
    out1.dat=two ? b.read() : a.read();
  }

  void update() {
    inventory=0; av=false; bv=false; a=0; b=0;
    wait();
    while (true) {
      const bool push=src.vld && src.rdy, pop=out1.vld && out1.rdy;
      inventory=inventory.read()+unsigned(push)-unsigned(pop);
      if (pop) { if (two) bv=false; else av=false; }
      if (shift) { b=a.read(); bv=true; av=false; }
      if (head.vld && head.rdy) { av=true; a=head.dat.read(); }
      wait();
    }
  }
};
