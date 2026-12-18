#pragma once
#include "../rules_common/edge_fifo.h"
using packet_t=sc_uint<16>;

// Two rendezvous inputs, one atomic Pop group, one result register.
// The register must be empty at entry. No simultaneous refill.
struct dut : sc_module {
  sc_in<bool> SC_NAMED(clk), SC_NAMED(rst_bar);
  msg_in<word_t> SC_NAMED(a), SC_NAMED(b);
  msg_out<packet_t> SC_NAMED(out);

  SC_CTOR(dut) {
#ifndef __SYNTHESIS__
    a.enable_port_access(); b.enable_port_access(); out.enable_port_access();
#endif
    SC_METHOD(select); sensitive << rst_bar << a.vld << b.vld << out.vld;
    SC_THREAD(run); sensitive << clk.pos(); reset_signal_is(rst_bar,false);
  }

  void select() {
    const bool free=rst_bar.read() && !out.vld.read();
    a.rdy=free && b.vld.read();
    b.rdy=free && a.vld.read();
  }

  void run() {
    out.vld=false; out.dat=0;
    wait();
    while (true) {
      if (out.vld.read() && out.rdy.read()) out.vld=false;
      if (a.vld.read() && a.rdy.read() && b.vld.read() && b.rdy.read()) {
        packet_t pair;
        pair.range(15,8)=a.dat.read(); pair.range(7,0)=b.dat.read();
        out.dat=pair; out.vld=true;
      }
      wait();
    }
  }
};
