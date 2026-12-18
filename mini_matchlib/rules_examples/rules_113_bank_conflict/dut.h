#pragma once
#include "../rules_common/edge_fifo.h"

// The two index messages request reads on the SAME edge. Even addresses
// use bank 0, odd addresses use bank 1. Each bank has one read port
// unless a second port is explicitly supplied. A and B do not alias.
enum mode { only_a, only_b, paired, dual_port, serialize_bad, overbook_bad };

struct dut : sc_module {
  sc_in<bool> SC_NAMED(clk), SC_NAMED(rst_bar), SC_NAMED(busy0);
  msg_in<word_t> SC_NAMED(a), SC_NAMED(b);
  msg_out<word_t> SC_NAMED(result);
  sc_signal<bool> SC_NAMED(eligible_a), SC_NAMED(eligible_b), SC_NAMED(conflict);
  sc_signal<unsigned> SC_NAMED(pending);
  const mode policy;

  SC_HAS_PROCESS(dut);
  dut(sc_module_name name,mode m) : sc_module(name),policy(m) {
#ifndef __SYNTHESIS__
    a.enable_port_access(); b.enable_port_access();
#endif
    SC_METHOD(grant); sensitive << pending << a.dat << b.dat << a.vld << b.vld << busy0;
    SC_THREAD(read); sensitive << clk.pos(); reset_signal_is(rst_bar,false);
  }

  void grant() {
    const bool x=a.dat.read()[0], y=b.dat.read()[0];
    const bool left=(pending.read()&1) && a.vld.read() && (x || !busy0.read());
    const bool right=(pending.read()&2) && b.vld.read() && (y || !busy0.read());
    const bool clash=left && right && x==y && policy!=dual_port;
    eligible_a=left; eligible_b=right; conflict=clash;
    if (policy==only_a || policy==only_b || policy==serialize_bad) {
      // Ordinary priority allocation is wrong for the paired contract.
      a.rdy=left; b.rdy=right && !clash;
    } else {
      const bool joint=left && right && (!clash || policy==overbook_bad);
      a.rdy=joint; b.rdy=joint;
    }
  }

  void read() {
    const unsigned table[8]={2,3,5,7,11,13,17,19};
    result.reset_push(); pending=0;
    wait();
    unsigned todo=policy==only_a ? 1 : policy==only_b ? 2 : 3;
    unsigned sum=0;
    pending=todo;
    do {
      wait();
      if (a.vld.read() && a.rdy.read()) { sum+=table[a.dat.read().to_uint() & 7]; todo&=~1u; }
      if (b.vld.read() && b.rdy.read()) { sum+=table[b.dat.read().to_uint() & 7]; todo&=~2u; }
      pending=todo;
    } while (todo);
    result.push(sum);
  }
};
