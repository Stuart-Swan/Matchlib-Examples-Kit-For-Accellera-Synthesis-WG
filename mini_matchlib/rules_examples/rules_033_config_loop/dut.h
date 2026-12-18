#pragma once
#include "../rules_common/edge_fifo.h"

// Appendix J "Configuration examples". Keep each bound evaluation in
// the loop and the mask use after the Pop. Both are governed by g.
struct dut : sc_module {
  sc_in<bool> SC_NAMED(clk), SC_NAMED(rst_bar);
  sc_in<word_t> SC_NAMED(count), SC_NAMED(mask);
  sync_in<> SC_NAMED(g);
  msg_in<word_t> SC_NAMED(in1);
  msg_out<word_t> SC_NAMED(out1);
  sc_signal<unsigned> SC_NAMED(bounds), SC_NAMED(masks);
  sc_signal<word_t> SC_NAMED(last_mask);
  sc_signal<bool> SC_NAMED(done);

  SC_CTOR(dut) {
    SC_THREAD(main);
    sensitive << clk.pos();
    reset_signal_is(rst_bar,false);
  }

  void main() {
    g.reset_pop(); in1.reset_pop(); out1.reset_push();
    bounds=0; masks=0; last_mask=0; done=false;
    wait();
    g.sync();
    unsigned uses=0;
    for (unsigned k=0; ; ++k) {
      bounds=k+1;
      if (k>=count.read().to_uint()) break;
      const word_t x=in1.pop();
      word_t y=x;
      if (x!=0) {                    // A zero input bypasses the mask.
        const word_t m=mask.read();
        last_mask=m; masks=++uses;
        y=x & m;
      }
      out1.push(y);
    }
    done=true;
  }
};
