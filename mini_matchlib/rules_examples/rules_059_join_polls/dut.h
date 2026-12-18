#pragma once
#include "../rules_common/attempt.h"
using pair_t = sc_uint<16>;

// A request-fed atomic join and one registered holding slot d.
// The output Pop cannot provide space to this edge's admission.
struct dut : sc_module {
  sc_in<bool> SC_NAMED(clk), SC_NAMED(rst_bar), SC_NAMED(gate);
  msg_in<word_t> SC_NAMED(a), SC_NAMED(b);
  msg_out<pair_t> SC_NAMED(out1);
  sc_signal<bool> SC_NAMED(full), SC_NAMED(join);
  sc_signal<pair_t> SC_NAMED(d), SC_NAMED(packed);

  SC_CTOR(dut) {
#ifndef __SYNTHESIS__
    a.enable_port_access(); b.enable_port_access(); out1.enable_port_access();
#endif
    SC_METHOD(combine);
    sensitive << rst_bar << gate << full << d << a.vld << a.dat << b.vld << b.dat;
    SC_THREAD(store); sensitive << clk.pos(); reset_signal_is(rst_bar,false);
  }

  void combine() {
    const bool open = rst_bar.read() && gate.read() && !full.read();
    a.rdy = open && b.vld.read();
    b.rdy = open && a.vld.read();
    join = open && a.vld.read() && b.vld.read();
    packed = (a.dat.read().to_uint()<<8) | b.dat.read().to_uint();
    out1.vld = full.read(); out1.dat = d.read();
  }

  void store() {
    full = false; d = 0;
    wait();
    while (true) {
      if (join.read()) { d = packed.read(); full = true; }
      else if (out1.vld.read() && out1.rdy.read()) full = false;
      wait();
    }
  }
};

struct producer : sc_module {
  sc_in<bool> SC_NAMED(clk), SC_NAMED(rst_bar);
  msg_out<word_t> SC_NAMED(out1);
  sc_signal<unsigned> SC_NAMED(returns), SC_NAMED(hits);
  const bool left;

  SC_HAS_PROCESS(producer);
  producer(sc_module_name name,bool first) : sc_module(name),left(first) {
#ifndef __SYNTHESIS__
    out1.enable_port_access();
#endif
    SC_THREAD(send); sensitive << clk.pos(); reset_signal_is(rst_bar,false);
  }

  void attempt(unsigned x,bool blocking=false) {
    const bool ok = send_word(out1,word_t(x),blocking);
    if (ok) hits = hits.read() | (1u<<returns.read());
    returns = returns.read()+1;
  }

  void send() {
#ifdef __SYNTHESIS__
    out1.reset_push();
#else
    out1.vld = false; out1.dat = 0;
#endif
    returns = 0; hits = 0;
    wait();
    if (left) {
      attempt(3); attempt(4); attempt(6);
      attempt(8,true);                  // Blocking from edge 4 through 6.
    } else {
      wait();
      attempt(5); attempt(7); attempt(9);
      wait();
      attempt(11);
    }
  }
};
