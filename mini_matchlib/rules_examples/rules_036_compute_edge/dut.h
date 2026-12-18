#pragma once
#include "../rules_common/edge_fifo.h"

// The final stage starts with one occupant. It owes a Pop and a local
// computation on an independent saved operand. Its output log survives exit.
struct dut : sc_module {
  sc_in<bool> SC_NAMED(clk), SC_NAMED(rst_bar), SC_NAMED(service);
  msg_in<word_t> SC_NAMED(in1);
  sc_signal<bool> SC_NAMED(live), SC_NAMED(retired), SC_NAMED(done);
  sc_signal<bool> SC_NAMED(finish), SC_NAMED(advance);
  sc_signal<word_t> SC_NAMED(operand), SC_NAMED(received), SC_NAMED(result);
  const bool same_edge;

  SC_HAS_PROCESS(dut);
  dut(sc_module_name name,bool same) : sc_module(name), same_edge(same) {
#ifndef __SYNTHESIS__
    in1.enable_port_access();
#endif
    SC_METHOD(select);
    sensitive << live << retired << done << in1.vld << service << rst_bar;
    SC_THREAD(stage);
    sensitive << clk.pos();
    reset_signal_is(rst_bar,false);
  }

  void select() {
    const bool active=rst_bar && live;
    const bool pop=active && !retired && in1.vld;
    in1.rdy=active && !retired;
    finish=active && !done && service;
    advance=active && done && (retired || (same_edge && pop));
  }

  void stage() {
    live=true; retired=false; done=false;
    operand=11; result=0; received=0;
    wait();
    while (true) {
      if (in1.vld && in1.rdy) {
        received=in1.dat.read();
        retired=true;
      }
      if (advance) live=false;
      if (finish) {
        result=word_t(operand.read()+4);
        done=true;
      }
      wait();
    }
  }
};
