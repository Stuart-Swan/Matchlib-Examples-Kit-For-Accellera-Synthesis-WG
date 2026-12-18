#pragma once
#include "../rules_common/edge_fifo.h"

// RULE 1, "A Write with two possible successors". The two local functions
// have no I/O. The observable Write is accompanied by an instrumentation
// strobe so a repeated value remains distinguishable from no assignment.
enum placement { original, split, late, duplicate };

struct dut : sc_module {
  sc_in<bool> SC_NAMED(clk), SC_NAMED(rst_bar), SC_NAMED(go);
  sc_signal<word_t> SC_NAMED(o1), SC_NAMED(local);
  sc_signal<unsigned> SC_NAMED(site);
  sc_signal<bool> SC_NAMED(wrote);
  const placement form;

  SC_HAS_PROCESS(dut);
  dut(sc_module_name name, placement p) : sc_module(name), form(p) {
    SC_THREAD(my_thread);
    sensitive << clk.pos();
    reset_signal_is(rst_bar,false);
  }

  void assign(word_t x) { o1.write(x); wrote=true; }

  void my_thread() {
    word_t some_value=21;
    local=some_value; o1=0; wrote=false; site=0;
    wait();
    for (int i=0; i<2; ++i) {
      site=1; wrote=false;
      wait();                                 // WAIT 1
      if (form==original || form==duplicate) assign(some_value);
      if (go.read()) {
        if (form==split) assign(some_value);
        some_value=word_t(some_value+10);     // some_function()
        local=some_value;
      } else {
        if (form==split) assign(some_value);
        site=2;
        wait();                               // WAIT 2
        wrote=false;
        if (form==duplicate) assign(some_value);
      }
      // some_other_function() has no effect on the tracked local.
      if (form==late) assign(some_value);
      site=3;
      wait();                                 // WAIT 3
    }
    site=0; wrote=false;
  }
};
