#include "dut.h"
#include "../rules_common/r2c_ledger.h"
#include <array>

// One vertex per complete unit. The paired transaction and the
// rendezvous are each already contracted to a single vertex.
enum Unit { C1, M, A, C2, R, C3, N };
using Values = std::array<unsigned,N>;

struct Graph {
  Values pred{};
  void link(Unit x,Unit y) { pred[y] |= 1u<<x; }

  bool fits(const Values& time,const Values& rank) const {
    for (unsigned y=0; y<N; ++y)
      for (unsigned x=0; x<N; ++x)
        if (pred[y] & (1u<<x))
          if (time[x]>time[y] || (time[x]==time[y] && rank[x]>=rank[y])) return false;
    return true;
  }

  bool acyclic() const {
    Values reach = pred;
    for (unsigned k=0; k<N; ++k)
      for (unsigned y=0; y<N; ++y)
        if (reach[y] & (1u<<k)) reach[y] |= reach[k];
    for (unsigned y=0; y<N; ++y) if (reach[y] & (1u<<y)) return false;
    return true;
  }

  bool ideal(unsigned subset) const {
    for (unsigned y=0; y<N; ++y)
      if ((subset & (1u<<y)) && (pred[y] & ~subset)) return false;
    return true;
  }
};

void audit(const Values& t) {
  Graph g;
  g.link(M,A);                                    // E5
  g.link(C1,C2); g.link(C2,C3);                  // J.R2CSuccession
  for (Unit u : {C1,M,A,C2}) g.link(u,R);         // RW4
  g.link(R,C3);
  const Values standard{{2,0,1,2,3,2}};          // M < A < C < RESET
  check(g.fits(t,standard) && g.acyclic(), "standard rank");
  unsigned ideals = 0;
  for (unsigned h=0; h<(1u<<N); ++h) ideals += g.ideal(h);
  // Either independent chain may appear without the other.
  check(ideals==11 && g.ideal(6) && g.ideal(9) && !g.ideal(4), "rank leaked into order");

  // Synthetic evidence checks on copies only. No new sampler is
  // attributed to the real DUT.
  Graph extra = g;
  extra.link(C2,A);
  const Values alternate{{1,0,2,1,3,1}};
  check(!extra.fits(t,standard) && extra.acyclic() && extra.fits(t,alternate),
        "an unavailable class rank was mistaken for a cycle");
  Graph cycle = g; cycle.link(A,M);
  check(!cycle.acyclic() && !cycle.fits(t,standard), "opposite strict edges");
  Values bad_time = t; bad_time[C3]=t[R];
  check(!g.fits(bad_time,standard), "new epoch placed on reset edge");
  std::cout << "Same edge M,A,C2,R=" << t[M] << "   complete ideals=" << ideals
            << "   extra edge fits standard=" << extra.fits(t,standard)
            << " alternate=" << extra.fits(t,alternate) << "\n";
}

struct Top : sc_module {
  sc_in<bool> SC_NAMED(clk), SC_NAMED(rst_bar);
  sc_signal<bool> SC_NAMED(restart);
  sc_signal<word_t> SC_NAMED(x);
  msg_channel<word_t> SC_NAMED(link);
  sync_channel<> SC_NAMED(sync1);
  sc_signal<unsigned> SC_NAMED(units), SC_NAMED(ordinal);
  dut u{"u"};
  bool checked = false;

  SC_CTOR(Top) {
    u.clk(clk); u.rst_bar(rst_bar); u.restart(restart); u.x(x);
    u.send(link); u.barrier(sync1);
#ifndef __SYNTHESIS__
    link.disable_spawn_in();
#endif
    SC_THREAD(peer); sensitive << clk.pos(); reset_signal_is(rst_bar,false);
    SC_THREAD(monitor); sensitive << clk.pos(); reset_signal_is(rst_bar,false);
  }

  void peer() {
    link.rdy = false; sync1.vld = false; x = 0; restart = false;
    wait();
    for (unsigned e=1; e<=8; ++e) {
      x = e<3 ? 4 : 8;
      link.rdy = e==3;
      sync1.vld = e==2 || e==3;
      restart = e==3 || e==4;
      wait();
    }
  }

  void monitor() {
    units = 0; ordinal = 0;
    wait(); wait();
    Values times{};
    r2c_ledger ledger;
    bool old_reset = false;
    for (unsigned e=1; e<=7; ++e) {
      const bool m = fire(link), a = sync1.vld.read() && sync1.rdy.read();
      const bool reset = restart.read() && !old_reset;
      const bool hold = restart.read() && old_reset;
      check(link.vld.read()==(e<=3) && (e>3 || link.dat.read()==42), "blocking offer");
      check(sync1.vld.read()==(e==2 || e==3) && sync1.rdy.read()==(e==3), "pair offers");
      check(m==(e==3) && a==m && reset==m && hold==(e==4), "ending inventory");
      check(u.comb.read()==(e<3 ? 5 : 9), "settled combinational value");
      const unsigned k = ledger.k;
      r2c_cycle sample(ledger,u.comb.read().to_uint(),!hold);
      const bool emitted = sample.step(m || a || reset,true);
      check(emitted==(e==1 || e==3 || e==5), "R2C emission");
      unsigned mask = 0;
      if (m) mask |= 1u<<M;
      if (a) mask |= 1u<<A;
      if (emitted) {
        check(k<3 && ledger.k==k+1 && ledger.epoch==(e==5 ? 1u : 0u), "R2C key");
        mask |= 1u<<(k==0 ? C1 : k==1 ? C2 : C3);
      }
      if (reset) { mask |= 1u<<R; ledger.restart(1); }
      for (unsigned i=0; i<N; ++i) if (mask & (1u<<i)) {
        check(!times[i], "duplicate observation"); times[i] = e;
      }
      units = mask; ordinal = ledger.k; old_reset = restart.read();
      wait();
    }
    check(times==Values{{1,3,3,3,3,5}}, "missing or displaced unit");
    audit(times);
    checked = true;
  }

  void trace(sc_trace_file *tf) {
    trace_bus(tf,link,"link");
    sc_trace(tf,sync1.vld,"sync_vld"); sc_trace(tf,sync1.rdy,"sync_rdy");
    sc_trace(tf,restart,"restart"); sc_trace(tf,u.comb,"comb");
    sc_trace(tf,units,"units"); sc_trace(tf,ordinal,"ordinal");
  }
};

int sc_main(int argc,char **argv) {
  simulation sim(argc,argv);
  Top top("top"); sim.bind(top);
  sim.start(); sc_start(13,SC_NS);
  return sim.result(top.checked);
}
