#pragma once
#include "../rules_common/edge_fifo.h"

enum loop_kind { original, hoisted, per_iteration, held_result, leak, resample };

struct dut : sc_module {
  sc_in<bool> SC_NAMED(clk), SC_NAMED(rst_bar);
  sc_in<word_t> SC_NAMED(i1);
  sc_out<word_t> SC_NAMED(o1);
  msg_out<word_t> SC_NAMED(report);
  const loop_kind kind;
  // Monitor physical expression executions, including equal-valued writes.
  sc_signal<unsigned> SC_NAMED(reads), SC_NAMED(writes);

  SC_HAS_PROCESS(dut);
  dut(sc_module_name name,loop_kind k) : sc_module(name),kind(k) {
    SC_THREAD(run); sensitive << clk.pos(); reset_signal_is(rst_bar,false);
  }

  void run() {
    report.reset_push(); o1=0; reads=0; writes=0;
    wait(); wait();                                  // Source anchor 1.
    word_t result=0;
    unsigned nr=0, nw=0;
    if (kind==original) {
      for (unsigned i=0;i<10;++i) {
        result=i1.read()*i; ++nr;
        o1.write(result); ++nw;
      }
      reads=nr; writes=nw;
      wait();                                        // One succeeding anchor.
    } else if (kind==hoisted) {
      const word_t x=i1.read(); reads=1;
      for (unsigned i=0;i<10;++i) result=x*i;
      o1.write(result); writes=1;
      wait();
    } else if (kind==per_iteration) {
      for (unsigned i=0;i<10;++i) {
        result=i1.read()*i; reads=++nr;
        o1.write(result); writes=++nw;
        wait();                                      // Ten real source waits.
      }
    } else {
      // Model ten physical steps of the single-interval design.
      // Here wait() clocks the implementation model. Only the outer
      // endpoints correspond to source anchors.
      word_t x=0;
      for (unsigned i=0;i<10;++i) {
        if (i==0 || kind==resample) { x=i1.read(); reads=++nr; }
        result=x*i;
        if (i==9 || kind==leak) { o1.write(result); writes=++nw; }
        wait();
      }
    }
    report.push(result);                            // Harness word after closure.
  }
};
