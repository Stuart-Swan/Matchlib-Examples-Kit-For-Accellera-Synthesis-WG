#pragma once
#include "../rules_common/edge_fifo.h"

// Q.CT.StaggeredInputGroupSpine with d = (0,1,2). One issued batch,
// so at most one position can be occupied. There is no demand for G1.
struct dut : sc_module {
  sc_in<bool> SC_NAMED(clk);
  sc_in<bool> SC_NAMED(rst_bar);
  msg_in<word_t> SC_NAMED(a);
  msg_in<word_t> SC_NAMED(b);
  msg_in<word_t> SC_NAMED(c);
  sc_signal<bool> SC_NAMED(pending);
  sc_signal<bool> SC_NAMED(at0);
  sc_signal<bool> SC_NAMED(at1);
  sc_signal<bool> SC_NAMED(at2);
  sc_signal<word_t> SC_NAMED(a0);
  sc_signal<word_t> SC_NAMED(a1);
  sc_signal<word_t> SC_NAMED(b1);
  // Three legs of the terminal handshake, in a,b,c order.
  sc_signal<word_t> dat[3], result[3];
  sc_signal<bool> vld[3], rdy[3];
  sc_signal<bool> SC_NAMED(retired);
  const int issue;

  SC_HAS_PROCESS(dut);
  dut(sc_module_name name, int first) : sc_module(name), issue(first) {
#ifndef __SYNTHESIS__
    a.enable_port_access(); b.enable_port_access(); c.enable_port_access();
#endif
    SC_METHOD(select);
    sensitive << pending << at0 << at1 << at2;
    SC_THREAD(run);
    sensitive << clk.pos();
    reset_signal_is(rst_bar, false);
  }

  void select() {
    // A head handshake also moves the complete old predecessor, if any.
    a.rdy = pending && !at0 && !at1 && !at2;
    b.rdy = pending && at0 && !at1;
    c.rdy = pending && at1 && !at2;
    // Only whole groups ever enter position 2. Its occupancy supplies
    // the resource test on every leg. The common request is independent.
    for (int i=0; i<3; ++i) {
      vld[i] = at2.read();
      rdy[i] = pending.read();
    }
  }

  void run() {
    pending = false; retired = false;
    at0 = false; at1 = false; at2 = false;
    a0 = 0; a1 = 0; b1 = 0;
    for (int i=0; i<3; ++i) { dat[i] = 0; result[i] = 0; }
    wait();
    if (issue>1) wait(issue-1);
    pending = true;
    wait();
    while (true) {
      if (a.vld && a.rdy) {
        a0 = a.dat.read();
        at0 = true;
      }
      if (b.vld && b.rdy) {
        a1 = a0.read();
        b1 = b.dat.read();
        at0 = false;
        at1 = true;
      }
      if (c.vld && c.rdy) {
        dat[0] = a1.read();
        dat[1] = b1.read();
        dat[2] = c.dat.read();
        at1 = false;
        at2 = true;
      }
      if (vld[0] && rdy[0] && vld[1] && rdy[1] && vld[2] && rdy[2]) {
        for (int i=0; i<3; ++i) result[i] = dat[i].read();
        at2 = false;
        pending = false;
        retired = true;
      }
      wait();
    }
  }
};
