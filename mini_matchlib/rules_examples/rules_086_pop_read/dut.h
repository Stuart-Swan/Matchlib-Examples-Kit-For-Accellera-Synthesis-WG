#pragma once
#include "../rules_common/edge_fifo.h"

// RULE 1. One iteration of the go / Pop / i1 example. Only the
// placement of the i1 expression changes between the two programs.
struct dut : sc_module {
  sc_in<bool> SC_NAMED(clk), SC_NAMED(rst_bar), SC_NAMED(go);
  sc_in<word_t> SC_NAMED(i1);
  sc_out<word_t> SC_NAMED(o1);
  msg_in<word_t> SC_NAMED(pop1);
  sc_signal<bool> SC_NAMED(read_done), SC_NAMED(popped), SC_NAMED(closed);
  sc_signal<word_t> SC_NAMED(sampled);
  const bool early;

  SC_HAS_PROCESS(dut);
  dut(sc_module_name name,bool rewrite) : sc_module(name),early(rewrite) {
    SC_THREAD(run); sensitive << clk.pos(); reset_signal_is(rst_bar,false);
  }

  word_t sample() {
    const word_t v=i1.read();
    sampled=v; read_done=true;
    return v;
  }

  void run() {
    pop1.reset_pop();
    o1=0; read_done=false; popped=false; closed=false; sampled=0;
    wait();
    do { wait(); } while (!go.read());
    word_t x=0;
    if (early) x=sample();             // Rewrite at the actual anchor.
    const word_t y=pop1.pop();
    popped=true;
    if (!early) x=sample();            // Original raw simulation.
    o1.write(x+y);
    wait();                            // Succeeding anchor of o1.
    closed=true;
  }
};
