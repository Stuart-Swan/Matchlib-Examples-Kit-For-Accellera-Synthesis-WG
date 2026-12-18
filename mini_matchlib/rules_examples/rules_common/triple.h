#pragma once
#include "staging.h"

// Examples 018-020. A depth-two ingress, optionally with an exclusive
// limit on all admitted but unretired items, including staged owners.
struct ingress : sc_module {
  sc_in<bool> SC_NAMED(clk), SC_NAMED(rst_bar), SC_NAMED(retire);
  msg_in<word_t> SC_NAMED(put);
  msg_out<word_t> SC_NAMED(head);
  sc_signal<unsigned> SC_NAMED(q), SC_NAMED(outstanding);
  sc_signal<word_t> SC_NAMED(first), SC_NAMED(second);
  const unsigned cap;  // Zero means no extra credit test.

  SC_HAS_PROCESS(ingress);
  ingress(sc_module_name name,unsigned limit) : sc_module(name), cap(limit) {
#ifndef __SYNTHESIS__
    put.enable_port_access(); head.enable_port_access();
#endif
    SC_METHOD(drive);
    sensitive << rst_bar << q << outstanding << first;
    SC_THREAD(run);
    sensitive << clk.pos();
    reset_signal_is(rst_bar,false);
  }

  void drive() {
    put.rdy = rst_bar && q.read()<2 && (!cap || outstanding.read()<cap);
    head.vld = rst_bar && q.read()>0;
    head.dat = first.read();
  }

  void run() {
    first = 0; second = 0; q = 0; outstanding = 0;
    wait();
    while (true) {
      const bool admit = put.vld && put.rdy;
      const bool take = head.vld && head.rdy;
      if (take && q.read()==2) first = second.read();
      if (admit) {
        if (q.read()==0 || take) first = put.dat.read();
        else second = put.dat.read();
      }
      q = q.read()+admit-take;
      outstanding = outstanding.read()+admit-retire.read();
      wait();
    }
  }
};

// Q.CT.LogicalInputGroup. Only physical representations reach this
// terminal. Joined paths fan one byte out to the three member legs.
// The raw admission ledger lives exclusively in the testbench.
struct terminal : sc_module {
  sc_in<bool> SC_NAMED(clk), SC_NAMED(rst_bar);
  msg_in<word_t> SC_NAMED(a), SC_NAMED(b), SC_NAMED(c);
  msg_out<word_t> SC_NAMED(out1);
  sc_out<bool> SC_NAMED(retire);
  sc_signal<bool> SC_NAMED(pending), SC_NAMED(full);
  sc_signal<word_t> SC_NAMED(u);
  const bool joined;
  const unsigned groups, first_issue;

  SC_HAS_PROCESS(terminal);
  terminal(sc_module_name name,bool shared,unsigned n,unsigned first)
      : sc_module(name), joined(shared), groups(n), first_issue(first) {
#ifndef __SYNTHESIS__
    a.enable_port_access(); b.enable_port_access(); c.enable_port_access();
    out1.enable_port_access();
#endif
    SC_METHOD(drive);
    sensitive << pending << a.vld << b.vld << c.vld << full << u;
    SC_THREAD(run);
    sensitive << clk.pos();
    reset_signal_is(rst_bar,false);
  }

  static word_t combine(word_t x,word_t y,word_t z) {
    return word_t(x + 16*y + 32*z);
  }

  void drive() {
    a.rdy = pending && b.vld && c.vld;
    b.rdy = pending && a.vld && c.vld;
    c.rdy = pending && a.vld && b.vld;
    retire = pending && a.vld && b.vld && c.vld;
    out1.vld = full.read();
    out1.dat = u.read();
  }

  void run() {
    pending = false; full = false; u = 0;
    wait();
    if (first_issue>1) wait(first_issue-1);
    for (unsigned j=0; j<groups; ++j) {
      pending = true;             // U is empty and exclusively reserved.
      do { wait(); } while (!retire);
      pending = false;
      u = joined ? a.dat.read() : combine(a.dat.read(),b.dat.read(),c.dat.read());
      full = true;
      do { wait(); } while (!(out1.vld && out1.rdy));
      full = false;
    }
  }
};

// Common wiring. Each example connects its own path(s) between the
// three ingress heads and the three terminal legs.
struct triple : sc_module {
  sc_in<bool> SC_NAMED(clk), SC_NAMED(rst_bar);
  msg_channel<word_t> SC_NAMED(pa), SC_NAMED(pb), SC_NAMED(pc), SC_NAMED(result);
  msg_channel<word_t> SC_NAMED(ha), SC_NAMED(hb), SC_NAMED(hc);
  msg_channel<word_t> SC_NAMED(ta), SC_NAMED(tb), SC_NAMED(tc);
  ingress qa, qb, qc;
  terminal pop;
  sc_signal<bool> SC_NAMED(retire);

  triple(sc_module_name name,unsigned cap,bool joined,unsigned n,unsigned first)
      : sc_module(name), qa("qa",cap), qb("qb",cap), qc("qc",cap), pop("pop",joined,n,first) {
    qa.clk(clk); qa.rst_bar(rst_bar); qa.retire(retire); qa.put(pa); qa.head(ha);
    qb.clk(clk); qb.rst_bar(rst_bar); qb.retire(retire); qb.put(pb); qb.head(hb);
    qc.clk(clk); qc.rst_bar(rst_bar); qc.retire(retire); qc.put(pc); qc.head(hc);
    pop.clk(clk); pop.rst_bar(rst_bar); pop.retire(retire);
    pop.a(ta); pop.b(tb); pop.c(tc); pop.out1(result);
#ifndef __SYNTHESIS__
    if (joined) {
      ha.disable_spawn_in(); hb.disable_spawn_in(); hc.disable_spawn_in();
      ta.disable_spawn_out(); tb.disable_spawn_out(); tc.disable_spawn_out();
    }
#endif
  }
};
