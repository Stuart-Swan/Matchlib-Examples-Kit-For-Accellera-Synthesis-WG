#pragma once

#include "sc_named.h"
#include <systemc-hls>
using namespace sc_hls;
using namespace sc_hls::msg_lib;

using word_t = sc_uint<8>;
using pair_t = sc_uint<16>;

// Appendix J, "Worked JoinFire binding with two outer channels".
// One packed slot d feeds two independent one-word slots e1 and e2.
// The output vld/dat registers *are* e1 and e2. The gate is always open.
class dut : public sc_module {
public:
  sc_in<bool> SC_NAMED(clk);
  sc_in<bool> SC_NAMED(rst_bar);
  msg_in<word_t>  SC_NAMED(in1);
  msg_in<word_t>  SC_NAMED(in2);
  msg_out<word_t> SC_NAMED(out1);
  msg_out<word_t> SC_NAMED(out2);

  sc_signal<bool>   SC_NAMED(d_push_vld);
  sc_signal<bool>   SC_NAMED(d_push_rdy);
  sc_signal<bool>   SC_NAMED(d_vld);
  sc_signal<pair_t> SC_NAMED(d_dat);
  sc_signal<bool>   SC_NAMED(d_rdy);
  sc_signal<bool>   SC_NAMED(e1_push_vld);
  sc_signal<bool>   SC_NAMED(e2_push_vld);

  SC_CTOR(dut) {
#ifndef __SYNTHESIS__
    // The DUT drives these handshake signals. The testbench still uses push/pop.
    in1.enable_port_access();
    in2.enable_port_access();
    out1.enable_port_access();
    out2.enable_port_access();
#endif
    SC_METHOD(couplers);
    sensitive << rst_bar << in1.vld << in2.vld << d_vld << out1.vld << out2.vld;

    SC_THREAD(main);
    sensitive << clk.pos();
    async_reset_signal_is(rst_bar, false);
  }

private:
  void couplers() {
    // JoinFire. Each ready depends on the OTHER request, even on an idle leg.
    const bool space = rst_bar.read() && !d_vld.read();
    in1.rdy = space && in2.vld.read();
    in2.rdy = space && in1.vld.read();
    d_push_vld = in1.vld.read() && in2.vld.read();
    d_push_rdy = space;

    // ForkABC. Only old space counts. A reader freeing a slot on this
    // edge cannot make that slot available to this edge's fork.
    const bool s1 = !out1.vld.read();
    const bool s2 = !out2.vld.read();
    d_rdy = s1 && s2;
    e1_push_vld = d_vld.read() && s2;
    e2_push_vld = d_vld.read() && s1;
  }

  void main() {
    d_vld = false;
    d_dat = 0;
    out1.vld = false;
    out2.vld = false;
    out1.dat = 0;
    out2.dat = 0;
    wait();

    while (true) {
      // Both producer handshakes coincide. Store one pair, preserving both fields.
      if (d_push_vld.read() && d_push_rdy.read()) {
        pair_t pair;
        pair.range(15, 8) = in1.dat.read();
        pair.range(7, 0) = in2.dat.read();
        d_dat = pair;
        d_vld = true;
      }

      // The three fork handshakes below are equal by the coupler equations.
      // sc_signal writes take effect together after all old values are read.
      if (d_vld.read() && d_rdy.read())
        d_vld = false;

      if (e1_push_vld.read() && !out1.vld.read()) {
        out1.dat = d_dat.read().range(15, 8);
        out1.vld = true;
      } else if (out1.vld.read() && out1.rdy.read()) {
        out1.vld = false;
      }

      if (e2_push_vld.read() && !out2.vld.read()) {
        out2.dat = d_dat.read().range(7, 0);
        out2.vld = true;
      } else if (out2.vld.read() && out2.rdy.read()) {
        out2.vld = false;
      }
      wait();
    }
  }
};
