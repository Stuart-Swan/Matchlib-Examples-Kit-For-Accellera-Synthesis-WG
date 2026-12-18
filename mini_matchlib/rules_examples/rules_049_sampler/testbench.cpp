#include "dut.h"
#include "../rules_common/r2c_ledger.h"
#include "../rules_common/small_order.h"
#include <vector>

// Mask bits denote Write(p) and Write(z). Activity and definedness
// belong to the network. Evidence is a separate qualification check.
struct slice {
  bool selected;
  unsigned mask;
  bool locked;
  bool valid() const { return selected ? mask>0 && mask<=3 : mask==0; }
  bool participates(bool active, unsigned defined) const {
    return valid() && selected && active && (mask & defined)==mask;
  }
  bool qualified(unsigned evidence) const {
    return valid() && (mask & evidence)==mask;
  }
};

struct Top : sc_module {
  sc_in<bool> SC_NAMED(clk), SC_NAMED(rst_bar);
  msg_channel<word_t> SC_NAMED(report);
  sc_signal<unsigned> SC_NAMED(redundant), SC_NAMED(env_size);
  sc_signal<unsigned> SC_NAMED(ordinary), SC_NAMED(wide), SC_NAMED(fresh), SC_NAMED(locked);
  dut u{"u"};
  std::vector<unsigned> env;
  bool checked = false;
  unsigned result = 0;

  SC_CTOR(Top) {
    u.clk(clk); u.rst_bar(rst_bar); u.report(report);
    SC_METHOD(frontier); sensitive << u.z;
    SC_THREAD(environment); sensitive << clk.pos(); reset_signal_is(rst_bar,false);
    SC_THREAD(monitor); sensitive << clk.pos(); reset_signal_is(rst_bar,false);
    SC_THREAD(sink); sensitive << clk.pos(); reset_signal_is(rst_bar,false);
  }

  // This method and parity are scheduled by the same z change.
  // Both see the old parity_input before signal updates, in either order.
  bool settled() const {
    return u.z.read()==word_t(u.q.read()+1) && u.parity_input.read()==u.z.read()
        && u.p.read()==bool(u.z.read()[0]);
  }
  void frontier() {
    if (!rst_bar.read()) return;
    if (u.p.read()==bool(u.z.read()[0])) {
      check(!settled(), "accepted a pending value-preserving parity evaluation");
      redundant = redundant.read()+1;
    }
  }

  void environment() {
    env_size = 0; env.clear();
    wait(); wait();
    for (unsigned i=0; i<6; ++i) {
      const unsigned v = u.z.read().to_uint();
      if (env.empty() || env.back()!=v) env.push_back(v);
      env_size = env.size();
      wait();
    }
  }

  void sink() {
    report.reset_pop();
    wait();
    result = report.pop().to_uint();
  }

  void monitor() {
    wait(); wait();
    const slice off{false,0,false}, narrow{true,1,false}, both{true,3,false},
                lock{true,1,true};
    check(off.valid() && !off.participates(true,3), "unselected C participated");
    for (bool mode : {false,true}) {
      const slice bad{true,0,mode};
      check(!bad.valid(), "accepted a selected empty slice");
    }
    r2c_ledger n,w,f,l;
    small_order pair_history;
    const unsigned values[] = {3,9,9,10,10,12}, changes[] = {1,2,2,3,3,4};
    const unsigned triggered[] = {1,2,3,4,4,5}, totals[] = {0,9,9,19,19,31};
    for (unsigned e=1; e<=6; ++e) {
      const unsigned z = u.z.read().to_uint(), p = u.p.read();
      const bool action = u.take.read(), request = e==3 || e==4;
      check(settled() && z==values[e-1] && action==(e%2==0), "incorrect operational sample");
      check(!fire(report), "premature report");
      const unsigned evidence = e==2 ? 1 : 3; // Deliberately incomplete copy on edge 2.
      check(both.qualified(evidence)==(e!=2) && narrow.qualified(evidence),
            "wrong evidence decision");
      check(both.participates(true,3) && !off.participates(true,3), "activity changed");
      r2c_cycle a(n,p,narrow.participates(true,3)), b(w,2*z+p,both.participates(true,3));
      r2c_cycle c(f,p,narrow.participates(true,3)), d(l,p,lock.participates(true,3));
      a.step(false,true);
      if (b.step(false,true) && e<=2) {
        pair_history.commit(e);
        if (e==2) pair_history.link(1,2);
      }
      c.step(false,true,action || request);
      d.step(false,true,lock.locked);
      ordinary = n.k; wide = w.k; fresh = f.k; locked = l.k;
      check(n.k==(e<4 ? 1u : 2u) && w.k==changes[e-1] && w.last==2*z+p,
            "missing evidence suppressed participation or emission");
      check(l.k==e && f.k==triggered[e-1], "doubled or missing fresh observation");
      // Erase every wide unit from the outer view. It still has proof ordinals.
      if (e==2) {
        pair_history.close();
        check(w.k==2 && n.k==1 && l.k==2, "wrong two-cycle proof history");
        check(pair_history.ideals(3)==std::set<unsigned>({0,1,3}) &&
              pair_history.ideals(0)==std::set<unsigned>({0}), "wrong outer erasure");
      }
      wait(100,SC_PS);
      check(u.samples.read()==e/2 && u.total.read()==totals[e-1], "proof changed sampler");
      check(env_size.read()==changes[e-1], "proof changed environment");
      std::cout << "edge " << e << "   actual=" << action << " request=" << request
                << "   p/pair/fresh/lock=" << n.k << "/" << w.k << "/" << f.k << "/"
                << l.k << "   H_env=" << env_size.read() << "\n";
      wait();
    }
    check(fire(report) && report.dat.read()==31 && redundant.read()==2,
          "wrong real sample total or missing redundant steps");
    check(env==std::vector<unsigned>({3,9,10,12}), "wrong independent change history");
    wait();
    check(result==31 && !fire(report), "checksum delivery");
    std::cout << "Rejected two unsettled cuts, two empty slices and incomplete evidence.\n";
    checked = true;
  }

  void trace(sc_trace_file *tf) {
    const std::string p = std::string(name())+".";
    trace_bus(tf,report,p+"report");
    sc_trace(tf,u.z,p+"z"); sc_trace(tf,u.p,p+"p"); sc_trace(tf,u.take,p+"take");
    sc_trace(tf,u.samples,p+"samples"); sc_trace(tf,u.total,p+"total");
    sc_trace(tf,redundant,p+"redundant"); sc_trace(tf,env_size,p+"env_size");
    sc_trace(tf,ordinary,p+"ordinary"); sc_trace(tf,wide,p+"wide");
    sc_trace(tf,fresh,p+"fresh"); sc_trace(tf,locked,p+"locked");
  }
};

int sc_main(int argc,char **argv) {
  simulation sim(argc,argv);
  Top trial("trial");
  sim.bind(trial); sim.start(); sc_start(12,SC_NS);
  return sim.result(trial.checked);
}
