#pragma once
#include "../rules_common/edge_fifo.h"

// Two physical storage locations implement a single outer channel.
// One overlap on move consumes A's old head and admits it to B.
struct dut : sc_module {
  sc_in<bool> SC_NAMED(clk), SC_NAMED(rst_bar);
  msg_channel<word_t> SC_NAMED(put), SC_NAMED(move), SC_NAMED(get);
  edge_fifo<> a{"a"}, b{"b"};

  SC_CTOR(dut) {
    a.clk(clk); a.rst_bar(rst_bar); a.put(put); a.get(move);
    b.clk(clk); b.rst_bar(rst_bar); b.put(move); b.get(get);
  }
};
