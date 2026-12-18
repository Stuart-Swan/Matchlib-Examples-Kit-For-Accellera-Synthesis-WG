#pragma once
#include "../rules_common/triple.h"

// Appendix Q, "Finite staggered illustration". Derive the next byte
// from the old partial cache and only the head being acquired here.
struct dut : triple {
  sc_signal<bool> SC_NAMED(v0), SC_NAMED(v1), SC_NAMED(v2);
  sc_signal<word_t> SC_NAMED(k0), SC_NAMED(k1), SC_NAMED(k2);

  SC_HAS_PROCESS(dut);
  dut(sc_module_name name,unsigned n,unsigned cap,unsigned first)
      : triple(name,cap,true,n,first) {
    SC_METHOD(select);
    sensitive << hb.vld << hc.vld << v0 << v1 << v2 << k2 << retire;
    SC_THREAD(update);
    sensitive << clk.pos();
    reset_signal_is(rst_bar,false);
  }

  static unsigned start(unsigned a) { return a & 15; }
  static unsigned add_b(unsigned k,unsigned b) { return (k + 16*(b & 15)) & 255; }
  static unsigned add_c(unsigned k,unsigned c) { return (k + 32*(c & 15)) & 255; }

  void select() {
    ta.vld = v2.read(); tb.vld = v2.read(); tc.vld = v2.read();
    ta.dat = k2.read(); tb.dat = k2.read(); tc.dat = k2.read();
    const bool room_c = !v2 || retire;
    const bool enter2 = room_c && v1 && hc.vld;
    const bool room_b = !v1 || enter2;
    const bool enter1 = room_b && v0 && hb.vld;
    hc.rdy = room_c && v1;
    hb.rdy = room_b && v0;
    ha.rdy = !v0 || enter1;
  }

  void update() {
    v0 = false; v1 = false; v2 = false;
    k0 = 0; k1 = 0; k2 = 0;
    wait();
    while (true) {
      const bool enter0 = ha.vld && ha.rdy;
      const bool enter1 = hb.vld && hb.rdy;
      const bool enter2 = hc.vld && hc.rdy;
      if (enter2) k2 = add_c(k1.read().to_uint(),hc.dat.read().to_uint());
      if (enter1) k1 = add_b(k0.read().to_uint(),hb.dat.read().to_uint());
      if (enter0) k0 = start(ha.dat.read().to_uint());
      v2 = enter2 || (v2 && !retire);
      v1 = enter1 || (v1 && !enter2);
      v0 = enter0 || (v0 && !enter1);
      wait();
    }
  }
};
