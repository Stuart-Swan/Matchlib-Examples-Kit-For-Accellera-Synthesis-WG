#pragma once
#include "../rules_common/edge_fifo.h"

// Appendix J, MoveAB. The shared wire is both a's Pop and b's Push.
// This single handshake cannot consume a word without also storing it in b.
template<unsigned Depth>
struct dut : sc_module {
  sc_in<bool> SC_NAMED(clk);
  sc_in<bool> SC_NAMED(rst_bar);
  msg_channel<word_t> SC_NAMED(in1);
  msg_channel<word_t> SC_NAMED(move);
  msg_channel<word_t> SC_NAMED(out1);
  edge_fifo<Depth> SC_NAMED(a);
  edge_fifo<1> SC_NAMED(b);

  SC_HAS_PROCESS(dut);
  explicit dut(sc_module_name name) : sc_module(name) {
    a.clk(clk); a.rst_bar(rst_bar);
    b.clk(clk); b.rst_bar(rst_bar);
    a.put(in1); a.get(move);
    b.put(move); b.get(out1);
  }
};
