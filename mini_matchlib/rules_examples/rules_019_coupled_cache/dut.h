#pragma once
#include "../rules_common/triple.h"

// Appendix Q, "Finite coupled illustration". The two registers store
// one byte per triple, with three owners at each occupied position.
struct dut : triple {
  sc_signal<bool> SC_NAMED(v0), SC_NAMED(v1), SC_NAMED(move);
  sc_signal<word_t> SC_NAMED(k0), SC_NAMED(k1);

  SC_HAS_PROCESS(dut);
  dut(sc_module_name name,unsigned n,unsigned cap,unsigned first)
      : triple(name,cap,true,n,first) {
    SC_METHOD(select);
    sensitive << ha.vld << hb.vld << hc.vld << v0 << v1 << k1 << retire;
    SC_THREAD(update);
    sensitive << clk.pos();
    reset_signal_is(rst_bar,false);
  }

  static unsigned join(unsigned a,unsigned b,unsigned c) {
    return ((a & 15) + 16*(b & 15) + 32*(c & 15)) & 255;
  }

  void select() {
    // The same physical K1 supplies all terminal legs. The output of the
    // terminal's ready network determines whether replacement is possible.
    ta.vld = v1.read(); tb.vld = v1.read(); tc.vld = v1.read();
    ta.dat = k1.read(); tb.dat = k1.read(); tc.dat = k1.read();
    const bool advance = v0 && (!v1 || retire);
    move = advance;
    const bool room = !v0 || advance;
    ha.rdy = room && hb.vld && hc.vld;
    hb.rdy = room && ha.vld && hc.vld;
    hc.rdy = room && ha.vld && hb.vld;
  }

  void update() {
    v0 = false; v1 = false;
    k0 = 0; k1 = 0;
    wait();
    while (true) {
      if (move) {
        v1 = true;
        k1 = k0.read();
      } else if (retire) v1 = false;
      if (ha.vld && ha.rdy && hb.vld && hb.rdy && hc.vld && hc.rdy) {
        v0 = true;
        k0 = join(ha.dat.read().to_uint(),hb.dat.read().to_uint(),hc.dat.read().to_uint());
      } else if (move) v0 = false;
      wait();
    }
  }
};
