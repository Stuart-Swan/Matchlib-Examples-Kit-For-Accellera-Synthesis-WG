#pragma once
#include "sc_named.h"
#include <systemc-hls>
using namespace sc_hls;
using namespace sc_hls::msg_lib;
using word_t = sc_uint<8>;

// Rules E4 and B.CT.FIFO. Both ends see the queue at cycle entry.
// A Pop cannot create space for a Push on the same edge, and an arriving
// word cannot supply a Pop on that edge. Depth 2 permits simultaneous
// Push and Pop when exactly one word is present.
template<unsigned Depth = 1>
class edge_fifo : public sc_module {
public:
  static_assert(Depth > 0, "positive FIFO only");
  sc_in<bool> SC_NAMED(clk);
  sc_in<bool> SC_NAMED(rst_bar);
  msg_in<word_t> SC_NAMED(put);
  msg_out<word_t> SC_NAMED(get);

  sc_signal<unsigned> SC_NAMED(used);
  sc_signal<word_t> data[Depth];

  SC_HAS_PROCESS(edge_fifo);
  explicit edge_fifo(sc_module_name name) : sc_module(name) {
#ifndef __SYNTHESIS__
    // Only the FIFO ends are pin driven. The peer selects its own interface.
    put.enable_port_access();
    get.enable_port_access();
#endif
    SC_METHOD(drive);
    sensitive << rst_bar << used << data[0];

    SC_THREAD(store);
    sensitive << clk.pos();
    reset_signal_is(rst_bar, false);
  }

private:
  void drive() {
    put.rdy = rst_bar.read() && used.read() < Depth;
    get.vld = rst_bar.read() && used.read() != 0;
    get.dat = data[0].read();
  }

  void store() {
    used = 0;
    for (unsigned i = 0; i < Depth; ++i) data[i] = 0;
    wait();
    while (true) {
      unsigned n = used.read();
      if (get.vld.read() && get.rdy.read()) {
        for (unsigned i = 1; i < n; ++i) data[i-1] = data[i].read();
        --n;
      }
      if (put.vld.read() && put.rdy.read()) {
        data[n] = put.dat.read();
        ++n;
      }
      used = n;
      wait();
    }
  }
};
