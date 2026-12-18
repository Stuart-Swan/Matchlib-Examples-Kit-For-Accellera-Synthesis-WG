#include "dut.h"
#include "../rules_common/r2c_ledger.h"
#include "../rules_common/small_order.h"
#include <vector>

// One record per completed proof group. A cut number identifies the
// within-cycle transition (1) or close (2). Projection copies whole records.
struct unit {
  char kind;
  unsigned edge, cut, ordinal, value;
};
using log_t = std::vector<unit>;
static log_t keep_c(const log_t& log) {
  log_t result;
  for (auto u : log) if (u.kind=='C') result.push_back(u);
  return result;
}
static bool same_values(const log_t& a, const log_t& b) {
  if (a.size()!=b.size()) return false;
  for (unsigned j=0; j<a.size(); ++j)
    if (a[j].ordinal!=b[j].ordinal || a[j].value!=b[j].value) return false;
  return true;
}

struct Top : sc_module {
  sc_in<bool> SC_NAMED(clk), SC_NAMED(rst_bar);
  msg_channel<word_t> SC_NAMED(out1);
  sc_signal<unsigned> SC_NAMED(projected), SC_NAMED(rebound), SC_NAMED(closed);
  dut u{"u"};
  unsigned received = 0;
  bool checked = false;

  SC_CTOR(Top) {
    u.clk(clk); u.rst_bar(rst_bar); u.out1(out1);
    SC_THREAD(sink); sensitive << clk.pos(); reset_signal_is(rst_bar,false);
    SC_THREAD(monitor); sensitive << clk.pos(); reset_signal_is(rst_bar,false);
  }

  void sink() {
    out1.reset_pop();
    wait();
    const word_t w = out1.pop();
    received = w.to_uint();
  }

  void monitor() {
    wait(); wait();
    r2c_ledger original, other;
    log_t b, alt;
    small_order chain;
    const unsigned sums[] = {3,9,11};
    for (unsigned e=1; e<=3; ++e) {
      const bool sent = fire(out1);
      check(sent==(e==1), "expected exactly one independent transfer");
      const unsigned v = 2*u.z.read().to_uint()+unsigned(u.p.read());
      check(v==2*sums[e-1]+1, "wrong frozen pair");
      r2c_cycle x(original,v), y(other,v);
      check(original.k==e-1 && other.k==e-1, "origin mismatch");
      if (sent) {
        b.push_back({'T',e,1,1,out1.dat.read().to_uint()});
        if (x.step(sent)) b.push_back({'C',e,1,original.k,original.last});
        if (y.step(false)) alt.push_back({'C',e,1,other.k,other.last});
        const log_t hidden = keep_c(b);
        projected = hidden.size(); rebound = alt.size();
        check(hidden.size()==1 && hidden[0].cut==1 && hidden[0].ordinal==1 &&
              hidden[0].value==7 && alt.empty(), "projection moved a record or rebinding kept it");
        std::cout << "After T   projected C=" << hidden.size()
                  << "   rebound C=" << alt.size() << "\n";
      }
      wait(100,SC_PS);    // The next registers are now visible.
      check(u.sample.read()==sums[e-1], "consumer sample changed");
      if (x.step(false,true)) b.push_back({'C',e,2,original.k,original.last});
      if (y.step(false,true)) alt.push_back({'C',e,2,other.k,other.last});
      const log_t hidden = keep_c(b);
      closed = other.k;
      check(same_values(hidden,alt) && original.k==e && other.k==e,
            "completed-cycle history mismatch");
      check(hidden.size()==e && hidden.back().edge==e && hidden.back().value==v &&
            hidden.back().cut==(e==1 ? 1u : 2u) && alt.size()==e &&
            alt.back().cut==2, "missed, moved or duplicated observation");
      if (original.k>=1 && original.k<=3) {
        const unsigned node = 1u<<(original.k-1);
        chain.commit(node);
        if (original.k>1) chain.link(node/2,node);
      }
      std::cout << "Origin after edge " << e << "   C=" << original.k << "/"
                << other.k << "   pair=(" << (v>>1) << "," << (v&1) << ")\n";
      wait();
    }
    chain.close();
    check(chain.ideals(5)==std::set<unsigned>({0,1,5}), "lost succession via erased C2");
    check(received==73 && b.size()==4 && b[0].value==73, "wrong peer history");
    checked = true;
  }

  void trace(sc_trace_file *tf) {
    const std::string p = std::string(name())+".";
    trace_bus(tf,out1,p+"out1");
    sc_trace(tf,u.z,p+"z"); sc_trace(tf,u.p,p+"p"); sc_trace(tf,u.sample,p+"sample");
    sc_trace(tf,projected,p+"projected_at_T"); sc_trace(tf,rebound,p+"rebound_at_T");
    sc_trace(tf,closed,p+"closed");
  }
};

int sc_main(int argc,char **argv) {
  simulation sim(argc,argv);
  Top trial("trial");
  sim.bind(trial); sim.start(); sc_start(8,SC_NS);
  return sim.result(trial.checked);
}
