#include "dut.h"
#include "../rules_common/sim.h"
#include <map>
#include <set>

// The horizons and property are fixed before any history is collected.
const unsigned target_end = 100, proposed = 120;
using History = std::map<unsigned,unsigned>;       // occurrence -> byte

bool safe(const History& h) {
  for (const auto& entry : h) if (entry.second>=32) return false;
  return true;
}

// All retained groups are independent singletons here. Restriction
// keeps both key and payload. Enumerate even unrealized subsets.
std::set<History> ideals(const History& h) {
  std::set<History> subsets{History{}};
  for (const auto& entry : h) {
    const auto old = subsets;
    for (auto item : old) { item.insert(entry); subsets.insert(item); }
  }
  return subsets;
}

struct Top : sc_module {
  sc_in<bool> SC_NAMED(clk), SC_NAMED(rst_bar);
  msg_channel<word_t> SC_NAMED(x), SC_NAMED(y), SC_NAMED(z);
  sc_signal<unsigned> SC_NAMED(retained);
  dut u;
  History cut[proposed+1];
  bool checked = false;

  SC_HAS_PROCESS(Top);
  Top(sc_module_name name,bool ref,bool bad=false) : sc_module(name),u("u",ref,bad) {
    u.clk(clk); u.rst_bar(rst_bar); u.x(x); u.y(y); u.z(z);
#ifndef __SYNTHESIS__
    x.disable_spawn_in(); y.disable_spawn_in(); z.disable_spawn_in();
#endif
    SC_THREAD(monitor); sensitive << clk.pos(); reset_signal_is(rst_bar,false);
  }

  void observe(History& h,msg_channel<word_t>& bus,unsigned id) {
    if (fire(bus)) check(h.emplace(id,bus.dat.read().to_uint()).second, "duplicate group");
  }

  void monitor() {
    x.rdy = false; y.rdy = false; z.rdy = false; retained = 0;
    wait();
    x.rdy = true; y.rdy = true; z.rdy = true;
    wait();
    for (unsigned e=1; e<=proposed; ++e) {
      check(fire(x)==(e==(u.source ? 80u : 20u)), "x timing");
      check(fire(y)==(e==(u.source ? 20u : 80u)), "y timing");
      check(fire(z)==(!u.source && e==110), "z timing");
      cut[e] = cut[e-1];
      observe(cut[e],x,1); observe(cut[e],y,2); observe(cut[e],z,4);
      unsigned mask = 0;
      for (const auto& item : cut[e]) mask |= item.first;
      retained = mask;
      if (e<proposed) wait();
    }
    checked = true;
  }

  void trace(sc_trace_file *tf) {
    const std::string p=std::string(name())+".";
    trace_bus(tf,x,p+"x"); trace_bus(tf,y,p+"y"); trace_bus(tf,z,p+"z");
    sc_trace(tf,retained,p+"retained");
  }
};

int sc_main(int argc,char **argv) {
  simulation sim(argc,argv);
  Top src("source",true), rtl("target",false), bad("corrupt",false,true);
  sim.bind(src); sim.bind(rtl); sim.bind(bad); sim.start();
  // The simulation ends 250 ps after edge 120. No unsearched transfer
  // appears in the trace past the declared comparison window.
  sc_start(proposed+0.75,SC_NS);
  const std::set<History> search(src.cut,src.cut+proposed+1);
  const History xy{{1,17},{2,23}}, xyz{{1,17},{2,23},{4,29}};
  check(rtl.cut[proposed]==xyz && !search.count(rtl.cut[proposed]), "120 search outcome");
  check(src.cut[target_end]==xy && rtl.cut[target_end]==xy, "revised exact match");
  check(search.count(rtl.cut[target_end])==1, "missing source witness at 100");
  for (const auto& h : search) check(safe(h), "source property");
  const auto witness = ideals(rtl.cut[target_end]);
  check(witness.size()==4, "independent-group ideals");
  // Check restriction closure for every observed history on either side.
  for (const Top* t : {&src,&rtl,&bad})
    for (const auto& h : t->cut) if (safe(h))
      for (const auto& sub : ideals(h)) check(safe(sub), "unsafe restriction");
  unsigned covered = 0, missed = 0;
  for (unsigned e=0; e<=target_end; ++e) {
    covered += witness.count(rtl.cut[e]);
    if (!search.count(rtl.cut[e])) ++missed;
    check(safe(rtl.cut[e]), "target property");
    check(bool(witness.count(bad.cut[e]))==(e<80), "payload-blind ideal check");
  }
  check(covered==101 && missed==60, "changed target set or confused exact and ideal coverage");
  check(!search.count(bad.cut[target_end]) && !safe(bad.cut[target_end]), "bad cut accepted");
  check(!witness.count(rtl.cut[proposed]), "claim silently widened");
  std::cout << "120 unresolved in search   100 matched   covered=" << covered
            << " exact misses=" << missed << " corrupt cut rejected\n";
  return sim.result(src.checked && rtl.checked && bad.checked);
}
