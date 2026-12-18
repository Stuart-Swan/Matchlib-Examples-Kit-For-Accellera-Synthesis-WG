#include "dut.h"
#include "../rules_common/small_order.h"

enum event_bit { Q1=1, Q2=2, S=4, NEXT=8 };

// Cumulative facts at a cut. Compare Issue against earlier Issues,
// and a next-interval Issue against the PREVIOUS completed edge.
bool legal(unsigned issued,unsigned completed,unsigned previous) {
  if ((issued&Q2) && !(issued&Q1)) return false;
  if ((completed&S) && (completed&(Q1|Q2))!=(Q1|Q2)) return false;
  if ((issued&NEXT) && !(previous&S)) return false;
  return true;
}

struct Top : sc_module {
  sc_in<bool> SC_NAMED(clk), SC_NAMED(rst_bar);
  msg_channel<word_t> SC_NAMED(a), SC_NAMED(b), SC_NAMED(c);
  sync_channel<> SC_NAMED(barrier);
  sc_signal<unsigned> SC_NAMED(issues), SC_NAMED(full), SC_NAMED(visible);
  dut u{"u"};
  bool checked=false, partner=false;

  SC_CTOR(Top) {
    u.clk(clk); u.rst_bar(rst_bar); u.q1(a); u.q2(b); u.next(c); u.fence(barrier);
#ifndef __SYNTHESIS__
    a.disable_spawn_in(); b.disable_spawn_in(); c.disable_spawn_in();
#endif
    SC_THREAD(receive); sensitive << clk.pos(); reset_signal_is(rst_bar,false);
    SC_THREAD(peer); sensitive << clk.pos(); reset_signal_is(rst_bar,false);
    SC_THREAD(monitor); sensitive << clk.pos(); reset_signal_is(rst_bar,false);
  }

  void receive() {
    a.rdy=false; b.rdy=false; c.rdy=false; wait();
    c.rdy=true; wait(4);
    b.rdy=true; wait();
    a.rdy=true;
  }

  void peer() {
    barrier.reset_push(); partner=false; wait(); wait(4);
    barrier.sync_write(); partner=true;
  }

  void monitor() {
    issues=0; full=0; visible=0; wait(); wait();
#ifdef __SYNTHESIS__
    const unsigned second=7, transfer=7, sync=7;
#else
    const unsigned second=4, transfer=5, sync=6;
#endif
    unsigned issued=0, committed=0, faults=0;
    small_order g;
    for (unsigned e=1;e<=10;++e) {
      check(a.vld.read()==(e>=4 && e<=6) && (!a.vld.read() || a.dat.read()==11), "q1 offer");
      check(b.vld.read()==(e>=second && e<=transfer) && (!b.vld.read() || b.dat.read()==22),
            "q2 offer");
      check(c.vld.read()==(e==sync+1) && (!c.vld.read() || c.dat.read()==33), "next offer");
      check(barrier.vld.read()==(e>=5 && e<=sync) && barrier.rdy.read()==(e==sync), "fence");
      const unsigned old=committed;
      if (a.vld.read()) issued|=Q1;
      if (b.vld.read()) issued|=Q2;
      if (c.vld.read()) issued|=NEXT;
      if (fire(a)) g.commit(Q1);
      if (fire(b)) g.commit(Q2);
      if (barrier.vld.read() && barrier.rdy.read()) g.commit(S);
      if (fire(c)) g.commit(NEXT);
      committed=g.vertices;
      const unsigned packet=committed^old;
      check(packet==((e==6 ? 1u : 0u)|(e==transfer ? 2u : 0u)|
                     (e==sync ? 4u : 0u)|(e==sync+1 ? 8u : 0u)), "whole edge");
      check(legal(issued,committed,old), "invalid actual history");
      if (e==second) faults+=!legal(issued&~Q1,committed,old);
      if (e==sync) {
        faults+=!legal(issued,committed&~Q1,old);
        faults+=!legal(issued|NEXT,committed,old);
      }
      issues=issued; full=committed; visible=committed&~Q1;
      wait(100,SC_PS);
      check(u.return1.read()==(e>=6) && u.return2.read()==(e>=transfer) &&
            u.closed.read()==(e>=sync), "real return times");
      check((visible.read()|unsigned(u.return1.read()))==full.read(), "hidden evidence lost");
      wait();
    }
    check(partner && faults==3 && committed==15, "missing control or endpoint");
    g.link(Q1,S); g.link(Q2,S); g.link(S,NEXT); g.close();
    const auto all=g.ideals(15), shown=g.ideals(14);
    check(all==std::set<unsigned>({0,1,2,3,7,15}), "full order");
    check(shown==std::set<unsigned>({0,2,6,14}), "restricted order");
    check(!all.count(Q2|S) && shown.count(Q2|S), "cut before hiding");
    std::cout << "q1=4/6 q2=" << second << "/" << transfer << " sync=" << sync
              << " next=" << sync+1 << " rejected cuts=" << faults
              << " full/visible ideals=" << all.size() << "/" << shown.size() << "\n";
    checked=true;
  }

  void trace(sc_trace_file *tf) {
    trace_bus(tf,a,"q1"); trace_bus(tf,b,"q2"); trace_bus(tf,c,"next");
    sc_trace(tf,barrier.vld,"sync_vld"); sc_trace(tf,barrier.rdy,"sync_rdy");
    sc_trace(tf,u.return1,"return1"); sc_trace(tf,u.return2,"return2");
    sc_trace(tf,u.closed,"closed"); sc_trace(tf,issues,"issues");
    sc_trace(tf,full,"full"); sc_trace(tf,visible,"visible");
  }
};

int sc_main(int argc,char **argv) {
  simulation sim(argc,argv);
  Top top("top"); sim.bind(top); sim.start(); sc_start(14,SC_NS);
  return sim.result(top.checked);
}
