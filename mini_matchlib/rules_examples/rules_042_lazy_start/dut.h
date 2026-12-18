#pragma once
#include "../rules_common/edge_fifo.h"

// K.CT.LazySimulation.Example, F=1 and m=2. Both staging moves are
// optional. Their destinations must be empty at the start of the edge.
struct dut : sc_module {
  sc_in<bool> SC_NAMED(clk), SC_NAMED(rst_bar);
  msg_in<word_t> SC_NAMED(head);
  msg_out<word_t> SC_NAMED(tail);
  sc_signal<bool> SC_NAMED(av), SC_NAMED(move);
  sc_signal<word_t> SC_NAMED(a);
  const bool lazy;

  SC_HAS_PROCESS(dut);
  dut(sc_module_name name,bool restricted) : sc_module(name),lazy(restricted) {
#ifndef __SYNTHESIS__
    head.enable_port_access(); tail.enable_port_access();
#endif
    SC_METHOD(select);
    sensitive << rst_bar << av << tail.vld << tail.rdy;
    SC_THREAD(step);
    sensitive << clk.pos();
    reset_signal_is(rst_bar,false);
  }

  void select() {
    // tail.rdy is the single outstanding Pop. An item already in A or
    // B owns that demand until retirement. Its successor must wait.
    const bool free_demand=tail.rdy && !tail.vld && !av;
    head.rdy=rst_bar && !av && (!lazy || free_demand);
    move=av && !tail.vld && (!lazy || tail.rdy);
  }

  void step() {
    av=false; a=0; tail.vld=false; tail.dat=0;
    wait();
    while (true) {
      if (tail.vld && tail.rdy) tail.vld=false;
      if (move) { tail.vld=true; tail.dat=a.read(); av=false; }
      if (head.vld && head.rdy) { a=head.dat.read(); av=true; }
      wait();
    }
  }
};
