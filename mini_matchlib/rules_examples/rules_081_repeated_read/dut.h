#pragma once
#include "../rules_common/edge_fifo.h"

enum program { conditional, unconditional, constant_only };

// The branch bit is supplied after the initial anchor. There is no
// synchronization between the two evaluation sites or before the Push.
struct dut : sc_module {
  sc_in<bool> SC_NAMED(clk), SC_NAMED(rst_bar);
  sc_in<word_t> SC_NAMED(z);
  msg_in<word_t> SC_NAMED(bit_in);
  msg_out<word_t> SC_NAMED(result);
  sc_signal<unsigned> SC_NAMED(site1), SC_NAMED(site2), SC_NAMED(uses);
  sc_signal<bool> SC_NAMED(done);
  const program mode;

  SC_HAS_PROCESS(dut);
  dut(sc_module_name name,program p) : sc_module(name),mode(p) {
    SC_THREAD(run); sensitive << clk.pos(); reset_signal_is(rst_bar,false);
  }

  word_t evaluate(sc_signal<unsigned>& record,unsigned& ordinal) {
    const word_t v = z.read();
    record = (++ordinal << 8) | v.to_uint();
    return v;
  }

  void run() {
    bit_in.reset_pop(); result.reset_push();
    site1 = 0; site2 = 0; uses = 0; done = false;
    wait(); wait();                         // Anchor a
    const word_t b = bit_in.pop();
    unsigned count = 0;
    word_t value = 14;
    if (mode==unconditional || (mode==conditional && b!=0)) {
      const word_t x = evaluate(site1,count);
      const word_t y = evaluate(site2,count);
      value = x+y;
    }
    uses = count;                            // Publish both uses together.
    result.push(value);
    done = true;
  }
};
