#pragma once
#include "../rules_common/edge_fifo.h"
using pair_t = sc_uint<16>;

// Guide section 9, "Two FIFOs, one atomic Pop group".
// This is one operation. Neither member can acquire a private copy early.
struct dut : sc_module {
  sc_in<bool> SC_NAMED(clk);
  sc_in<bool> SC_NAMED(rst_bar);
  sc_in<bool> SC_NAMED(guard);
  msg_in<word_t> SC_NAMED(a);
  msg_in<word_t> SC_NAMED(b);
  msg_out<pair_t> SC_NAMED(result);
  sc_signal<bool> SC_NAMED(pending);

  SC_CTOR(dut) {
#ifndef __SYNTHESIS__
    a.enable_port_access();
    b.enable_port_access();
#endif
    SC_METHOD(join);
    sensitive << pending << guard << a.vld << b.vld;
    SC_THREAD(main);
    sensitive << clk.pos();
    reset_signal_is(rst_bar, false);
  }

  void join() {
    // Shared pending request, separate physical readies. Neither ready
    // depends on the other ready. Both overlaps require both old heads.
    const bool enabled = pending.read() && guard.read();
    a.rdy = enabled && b.vld.read();
    b.rdy = enabled && a.vld.read();
  }

  void main() {
    result.reset_push();
    pending = false;
    wait();

    pending = true;  // Both requests exist before either item arrives.
    do { wait(); } while (!(a.vld.read() && a.rdy.read() &&
                            b.vld.read() && b.rdy.read()));
    pair_t pair;
    pair.range(15, 8) = a.dat.read();
    pair.range(7, 0) = b.dat.read();
    pending = false;
    result.push(pair);
  }
};
