#pragma once
#include "../rules_common/edge_fifo.h"

// The phase model runs two local preparation steps in one window.
// Their order is an explicit parameter, independent of SystemC process order.
enum rule { grant_p, grant_q, first_arrival };
enum participant { P=1, Q=2 };

struct window : sc_module {
  sc_in<bool> SC_NAMED(clk), SC_NAMED(rst_bar);
  const rule law;
  const unsigned want;
  const bool reverse;
  sc_signal<unsigned> SC_NAMED(first_step), SC_NAMED(reached);

  SC_HAS_PROCESS(window);
  window(sc_module_name name,rule r,unsigned w,bool rev)
      : sc_module(name),law(r),want(w),reverse(rev) {
    SC_THREAD(run); sensitive << clk.pos(); reset_signal_is(rst_bar,false);
  }

  void prepare(unsigned who,unsigned& cursor) const {
    if (!(want&who)) return;                     // This word defers.
    const bool allowed=law==first_arrival ? cursor==0 :
                       who==unsigned(law==grant_p ? P : Q);
    if (allowed) cursor|=who;                    // No Issue or FIFO write.
  }

  void run() {
    first_step=0; reached=0;
    wait(); wait();
    unsigned cursor=0;
    prepare(reverse ? Q : P,cursor);
    first_step=cursor;
    prepare(reverse ? P : Q,cursor);
    reached=cursor;
  }
};

struct producer : sc_module {
  sc_in<bool> SC_NAMED(clk), SC_NAMED(rst_bar);
  sc_in<unsigned> SC_NAMED(reached);
  msg_out<word_t> SC_NAMED(tx);
  const unsigned id;
  SC_HAS_PROCESS(producer);
  producer(sc_module_name name,unsigned which) : sc_module(name),id(which) {
    SC_THREAD(run); sensitive << clk.pos(); reset_signal_is(rst_bar,false);
  }
  void run() {
    tx.reset_push(); wait(); wait(2);
    // A separate launch stage makes a preparation-only step observable.
    if (!(reached.read()&id)) wait();
    tx.push(40+id);
  }
};
