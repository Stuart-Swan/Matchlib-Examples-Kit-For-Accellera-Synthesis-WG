#include "dut.h"
#include "../rules_common/sim.h"
#include <array>
#include <vector>

// Fields identify local occurrences and the two reader values. Zero
// means absent in this example, whose only configuration value is 7.
using group = std::array<unsigned,4>;
using groups = std::vector<group>;
struct occurrence { unsigned edge; group unit; };
using history = std::vector<occurrence>;

static groups through(const history& h,unsigned edge) {
  groups result;
  for (const auto& x:h) if (x.edge<=edge) result.push_back(x.unit);
  return result;
}

static bool paired_match(const groups& a,const groups& b) {
  for (const auto& g:a) if (!g[0] || !g[1]) return false;
  return a==b;
}

struct Top : sc_module {
  sc_in<bool> SC_NAMED(clk), SC_NAMED(rst_bar);
  sc_signal<word_t> SC_NAMED(cfg);
  sync_channel<> SC_NAMED(barrier);
  sc_signal<unsigned> SC_NAMED(key_count), SC_NAMED(anchor_groups);
  dut u;
  history log;
  bool checked = false;

  SC_HAS_PROCESS(Top);
  Top(sc_module_name name,bool paired,int first) : sc_module(name),u("u",paired,first) {
    u.clk(clk); u.rst_bar(rst_bar); u.cfg(cfg); u.left(barrier); u.right(barrier);
    cfg = 7;
    SC_THREAD(monitor); sensitive << clk.pos(); reset_signal_is(rst_bar,false);
  }

  void monitor() {
    wait(); wait();
    const unsigned t = u.first;
    unsigned keys = 0, anchors = 0;
    for (unsigned e=1; e<=12; ++e) {
      const unsigned pin = cfg.read().to_uint();
      const unsigned p0 = u.p_done.read(), q0 = u.q_done.read();
      const bool commit = barrier.vld && barrier.rdy;
      check(barrier.vld.read()==(u.paired && ((e>=4 && e<=t) || e==t+2)),
            "P lost its offer or repeated it");
      check(barrier.rdy.read()==(u.paired && (e==t || e==t+2)), "Q offer");
      wait(100,SC_PS);
      const unsigned p = u.p_done.read(), q = u.q_done.read();
      const bool lp = p!=p0, rq = q!=q0;
      check(lp==rq && lp==(e==t || (u.paired && e==t+2)), "endpoint completion");
      check(p==q && p==unsigned(e>=t)+unsigned(u.paired && e>=t+2), "occurrence number");
      check(u.p_value.read()==(e>t ? 7 : 0) && u.q_value.read()==(e>t ? 7 : 0),
            "reader operands");
      const unsigned pv = lp && p==1 ? pin : 0, qv = rq && q==1 ? pin : 0;
      if (commit) {
        check(lp && rq, "incomplete pair");
        log.push_back({e,{{p,q,pv,qv}}});
      } else if (!u.paired) {
        if (lp) log.push_back({e,{{p,0,pv,0}}});
        if (rq) log.push_back({e,{{0,q,0,qv}}});
      }
      if (lp && p==1) {
        for (const auto& x:log) {
          keys += (x.unit[2]!=0)+(x.unit[3]!=0);
          anchors += x.unit[2]!=0 || x.unit[3]!=0;
        }
      }
      key_count = keys; anchor_groups = anchors;
      check(keys==(e<t ? 0u : 2u) && anchors==(e<t ? 0u : u.paired ? 1u : 2u),
            "incorrect grouping of CO1 keys");
      wait();
    }
    const groups expected = u.paired ? groups{{{1,1,7,7}},{{2,2,0,0}}}
                                     : groups{{{1,0,7,0}},{{0,1,0,7}}};
    check(through(log,12)==expected, "group identity or membership");
    std::cout << name() << "   initial edge=" << t << "   keys=" << keys
              << "   anchor groups=" << anchors << "\n";
    checked = true;
  }

  void trace(sc_trace_file *tf) {
    const std::string k = std::string(name())+".";
    sc_trace(tf,cfg,k+"cfg"); sc_trace(tf,barrier.vld,k+"vld");
    sc_trace(tf,barrier.rdy,k+"rdy"); sc_trace(tf,u.p_done,k+"p");
    sc_trace(tf,u.q_done,k+"q"); sc_trace(tf,u.p_value,k+"p_value");
    sc_trace(tf,u.q_value,k+"q_value"); sc_trace(tf,key_count,k+"keys");
    sc_trace(tf,anchor_groups,k+"groups");
  }
};

int sc_main(int argc,char **argv) {
  simulation sim(argc,argv);
  Top unary("unary",false,6), a("early",true,6), b("late",true,9);
  sim.bind(unary); sim.bind(a); sim.bind(b);
  sim.start(); sc_start(17,SC_NS);
  const auto left = through(a.log,6), right = through(b.log,9);
  check(!paired_match(left,through(b.log,6)), "pending partner accepted");
  check(paired_match(left,right), "different completion clocks prevented matching");
  const auto full = through(a.log,12);
  auto swapped = through(b.log,12);
  check(paired_match(full,swapped), "complete inventory mismatch");
  if (swapped.size()==2) {
    std::swap(swapped[0][1],swapped[1][1]);
    check(!paired_match(full,swapped), "accepted crossed partners with equal counts");
  }
  auto half = left;
  if (!half.empty()) {
    half[0][1] = 0; half[0][3] = 0;
    check(!paired_match(half,half), "retained one paired endpoint alone");
  }
  std::cout << "Matched 6 with 9. Rejected pending, crossed and partial pairs.\n";
  return sim.result(unary.checked && a.checked && b.checked);
}
