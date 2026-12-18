#pragma once
#include "../rules_common/edge_fifo.h"
using pair_t=sc_uint<16>;

enum network { direct, factored, self_gated };

// Two finite acyclic realizations of a gated join. Each output depends
// only on the current registered roots, possibly via two internal nets.
struct join_net : sc_module {
  sc_in<bool> SC_NAMED(gate);
  msg_in<word_t> SC_NAMED(a), SC_NAMED(b);
  msg_out<pair_t> SC_NAMED(out);
  sc_signal<bool> SC_NAMED(enabled), SC_NAMED(pair_present);
  const network kind;

  SC_HAS_PROCESS(join_net);
  join_net(sc_module_name name,network n) : sc_module(name),kind(n) {
#ifndef __SYNTHESIS__
    a.enable_port_access(); b.enable_port_access(); out.enable_port_access();
#endif
    if (kind==direct) {
      SC_METHOD(flat);
      sensitive << gate << a.vld << b.vld << a.dat << b.dat << out.rdy;
    } else {
      SC_METHOD(local); sensitive << gate << a.vld << b.vld << out.rdy;
      SC_METHOD(combine);
      sensitive << enabled << pair_present << gate << a.vld << b.vld << a.dat << b.dat;
    }
  }

  void flat() {
    a.rdy=gate.read() && b.vld.read() && out.rdy.read();
    b.rdy=gate.read() && a.vld.read() && out.rdy.read();
    out.vld=gate.read() && a.vld.read() && b.vld.read();
    out.dat=(a.dat.read().to_uint()<<8) | b.dat.read().to_uint();
  }

  void local() {
    enabled=gate.read() && out.rdy.read();
    pair_present=a.vld.read() && b.vld.read();
  }

  void combine() {
    a.rdy=enabled.read() && b.vld.read() && (kind!=self_gated || a.vld.read());
    b.rdy=enabled.read() && a.vld.read();
    const bool valid=gate.read() && pair_present.read();
    out.vld=valid;
    pair_t payload=0;
    payload.range(15,8)=a.dat.read(); payload.range(7,0)=b.dat.read();
    out.dat=valid ? payload : pair_t(0);       // This binding ignores invalid data.
  }
};
