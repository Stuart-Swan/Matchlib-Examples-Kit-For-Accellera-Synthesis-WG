#pragma once
#include "../rules_common/edge_fifo.h"

// Two positions. In the staggered case only a is acquired at 0 and
// b joins at 1. In the coupled control both are acquired at 0.
struct dut : sc_module {
  sc_in<bool> SC_NAMED(clk), SC_NAMED(rst_bar);
  msg_in<word_t> SC_NAMED(a), SC_NAMED(b);
  msg_out<word_t> SC_NAMED(x), SC_NAMED(y);
  sc_signal<bool> SC_NAMED(first), SC_NAMED(last), SC_NAMED(join);
  sc_signal<word_t> SC_NAMED(u), SC_NAMED(v), SC_NAMED(left), SC_NAMED(right);
  const bool coupled;

  SC_HAS_PROCESS(dut);
  dut(sc_module_name name,bool together) : sc_module(name),coupled(together) {
#ifndef __SYNTHESIS__
    a.enable_port_access(); b.enable_port_access();
    x.enable_port_access(); y.enable_port_access();
#endif
    SC_METHOD(select);
    sensitive << rst_bar << x.rdy << y.rdy << a.vld << b.vld
              << first << last << left << right;
    SC_THREAD(update);
    sensitive << clk.pos();
    reset_signal_is(rst_bar,false);
  }

  void select() {
    const bool demand=rst_bar && x.rdy && y.rdy;
    const bool begin=demand && !first && !last;
    const bool advance=demand && first && !last;
    a.rdy=begin && (!coupled || b.vld);
    b.rdy=coupled ? (begin && a.vld) : advance;
    join=advance && (coupled || b.vld);
    x.vld=last && y.rdy; x.dat=left.read();
    y.vld=last && x.rdy; y.dat=right.read();
  }

  void update() {
    first=false; last=false; u=0; v=0; left=0; right=0;
    wait();
    while (true) {
      if (a.rdy && a.vld) {
        first=true; u=a.dat.read();
        if (coupled) v=b.dat.read();
      }
      if (join) {
        left=u.read(); right=coupled ? v.read() : b.dat.read();
        first=false; last=true;
      }
      if (x.vld && x.rdy && y.vld && y.rdy) last=false;
      wait();
    }
  }
};
