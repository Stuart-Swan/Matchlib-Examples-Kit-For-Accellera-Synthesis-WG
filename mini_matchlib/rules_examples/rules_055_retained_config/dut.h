#pragma once
#include "../rules_common/edge_fifo.h"

enum disposition { retain, renew, stale_use, drift };

// Reset covers the sync endpoints and the parity component. The
// environment keeps the old committed pin for a retention contract.
struct dut : sc_module {
  sc_in<bool> SC_NAMED(clk), SC_NAMED(rst_bar), SC_NAMED(clear);
  sc_in<word_t> SC_NAMED(cfg);
  sync_in<> SC_NAMED(g);
  sc_signal<unsigned> SC_NAMED(request), SC_NAMED(binding);
  sc_signal<bool> SC_NAMED(start), SC_NAMED(evaluated), SC_NAMED(bit_out);
  sc_signal<word_t> SC_NAMED(q);
  const disposition mode;

  SC_HAS_PROCESS(dut);
  dut(sc_module_name name,disposition m) : sc_module(name),mode(m) {
    SC_METHOD(ready); sensitive << request << clear;
    SC_METHOD(parity); sensitive << q;
    SC_THREAD(reader); sensitive << clk.pos(); reset_signal_is(rst_bar,false);
  }

  void ready() { g.rdy = request.read()!=0 && !clear.read(); }
  void parity() { bit_out = q.read()[0]; }

  void reader() {
    request = 0; binding = 0; start = false; evaluated = false; q = 1;
    wait();
    request = 1;
    bool held = false;
    for (unsigned e=1; e<=12; ++e) {
      wait();
      start = false; evaluated = false;
      if (clear) {
        held = true; q = 1; request = 0;
        if (mode==renew || mode==stale_use) binding = 0;
        continue;
      }
      if (held) {
        held = false; start = true;
        if (mode==renew) request = 3;   // Fresh identity in the new epoch.
      }
      if (g.rdy.read() && g.vld.read()) {
        binding = request.read();
        request = 0;
      }
      if (e==3 || e==9) {
        // stale_use deliberately bypasses the missing transaction.
        if (binding.read()!=0 || mode==stale_use) {
          q = cfg.read();
          evaluated = true;
        }
      }
      if (e==3) request = 2;            // Still pending at reset.
    }
  }
};
