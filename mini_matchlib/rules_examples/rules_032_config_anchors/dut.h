#pragma once
#include "../rules_common/edge_fifo.h"

// Appendix S.5. The clocked reader has three real synchronizations.
// Its instrumentation records actual evaluations, independent of which
// observations the testbench retains.
struct dut : sc_module {
  sc_in<bool> SC_NAMED(clk), SC_NAMED(rst_bar);
  sc_in<word_t> SC_NAMED(cfg);
  sync_in<> SC_NAMED(g);
  sc_signal<unsigned> SC_NAMED(site), SC_NAMED(uses);
  sc_signal<word_t> SC_NAMED(sample);
  const bool use_initial, use_after;

  SC_HAS_PROCESS(dut);
  dut(sc_module_name name,bool initial,bool after)
    : sc_module(name), use_initial(initial), use_after(after) {
    SC_THREAD(reader);
    sensitive << clk.pos();
    reset_signal_is(rst_bar,false);
  }

  void evaluate() {
    sample=cfg.read();
    uses=uses.read()+1;
  }

  void reader() {
    g.reset_pop();
    site=0; uses=0; sample=0;
    wait();
    wait();                      // a
    site=1;
    if (use_initial) evaluate();
    g.sync();
    site=2;                      // g
    if (use_after) evaluate();
    wait();                      // h
    site=3;
    if (use_after) evaluate();
  }
};

// The modeled writer's pending assignment and the synchronization offer
// are established together. The writer never derives cfg from its reader.
struct writer : sc_module {
  sc_in<bool> SC_NAMED(clk), SC_NAMED(rst_bar);
  sc_out<word_t> SC_NAMED(cfg);
  sync_out<> SC_NAMED(g);
  sc_out<bool> SC_NAMED(pending);

  SC_CTOR(writer) {
    SC_THREAD(write_cfg);
    sensitive << clk.pos();
    reset_signal_is(rst_bar,false);
  }

  void write_cfg() {
    cfg=3; pending=false; g.reset_push();
    wait();
    wait(3);
    while (!g.rdy.read()) wait();
    cfg.write(7);
    pending=true;
    g.sync();
    pending=false;
  }
};
