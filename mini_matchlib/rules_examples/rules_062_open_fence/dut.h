#pragma once
#include "../rules_common/edge_fifo.h"

// Explicit schedule for a Push q, a prepared unary wait s and a later
// Push on another interface. The closing wait can be reached before q
// completes. An injected early Issue is a negative control.
struct dut : sc_module {
  sc_in<bool> SC_NAMED(clk), SC_NAMED(rst_bar), SC_NAMED(enable);
  msg_out<word_t> SC_NAMED(put), SC_NAMED(next);
  sc_signal<bool> SC_NAMED(pending), SC_NAMED(release), SC_NAMED(closed);
  sc_signal<unsigned> SC_NAMED(edge);
  const bool has_q;
  const unsigned inject;

  SC_HAS_PROCESS(dut);
  dut(sc_module_name name,bool prior,unsigned premature)
      : sc_module(name),has_q(prior),inject(premature) {
#ifndef __SYNTHESIS__
    put.enable_port_access(); next.enable_port_access();
#endif
    SC_METHOD(drive);
    sensitive << rst_bar << edge << pending << enable << put.rdy << closed << sent << done;
    SC_THREAD(step); sensitive << clk.pos(); reset_signal_is(rst_bar,false);
  }

  sc_signal<bool> SC_NAMED(sent), SC_NAMED(done);
  void drive() {
    const bool active = rst_bar.read() && edge.read()!=0;
    const bool fill = edge.read()==1;
    const bool push = active && has_q && !sent.read();
    put.vld = push; put.dat = fill ? 17 : 42;
    const bool fence = !has_q || sent.read() || (push && !fill && put.rdy.read());
    release = active && pending.read() && enable.read() && fence;
    const bool start = inject ? edge.read()>=inject : closed.read();
    next.vld = active && start && !done.read();
    next.dat = 73;
  }

  void step() {
    edge = 0; pending = false; closed = false; sent = false; done = false;
    wait();
    edge = 1;
    while (true) {
      wait();
      if (edge.read()==1) pending = true;
      if (edge.read()>1 && put.vld.read() && put.rdy.read()) sent = true;
      if (release.read()) { closed = true; pending = false; }
      if (next.vld.read() && next.rdy.read()) done = true;
      edge = edge.read()+1;
    }
  }
};
