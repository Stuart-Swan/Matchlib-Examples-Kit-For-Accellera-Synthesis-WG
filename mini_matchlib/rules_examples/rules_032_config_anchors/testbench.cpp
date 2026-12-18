#include "dut.h"
#include "../rules_common/sim.h"
#include <vector>
#include <utility>

using records=std::vector<std::pair<unsigned,unsigned>>;  // anchor ID, value
enum observation { retained, transaction };

struct Top : sc_module {
  sc_in<bool> SC_NAMED(clk), SC_NAMED(rst_bar);
  sync_channel<> SC_NAMED(pair1);
  sc_signal<word_t> SC_NAMED(cfg);
  sc_signal<bool> SC_NAMED(pending);
  dut p;
  writer *w=nullptr;
  const observation view;
  bool checked=false;

  SC_HAS_PROCESS(Top);
  Top(sc_module_name name,observation v,bool modeled,bool use)
    : sc_module(name),p("reader",v==retained,use),view(v) {
    p.clk(clk); p.rst_bar(rst_bar); p.cfg(cfg); p.g(pair1);
    if (modeled) {
      w=new writer("writer");
      w->clk(clk); w->rst_bar(rst_bar); w->cfg(cfg); w->g(pair1); w->pending(pending);
    } else {
      SC_THREAD(environment);
      sensitive << clk.pos();
      reset_signal_is(rst_bar,false);
    }
    SC_THREAD(monitor);
    sensitive << clk.pos();
    reset_signal_is(rst_bar,false);
  }
  ~Top() override { delete w; }

  void environment() {
    cfg=3; pair1.reset_push();
    wait();
    wait(3);
    while (!pair1.rdy.read()) wait();
    cfg=7;                      // Environment drive, outside the process inventory.
    pair1.sync_write();
  }

  void monitor() {
    wait(); wait();
    records reads, writes, configs;
    unsigned prev=0;
    for (int t=1; t<=7; ++t) {
      const bool commit=pair1.vld && pair1.rdy;
      const unsigned pin=cfg.read().to_uint();
      check(pin==(t<4 ? 3u : 7u), "cfg changed outside its window");
      check(pair1.rdy.read()==(t>=2 && t<=4) && pair1.vld.read()==(t==4),"handshake");
      check(pending.read()==(w && t==4),"process Write inventory");
      if (commit && pending) writes.emplace_back(2,pin);
      if (commit && view==transaction) configs.emplace_back(2,pin);
      wait(100,SC_PS);
      const unsigned anchor=p.site.read();
      check(anchor==(t<4 ? 1u : t==4 ? 2u : 3u), "reader anchor");
      if (anchor!=prev && view==retained) reads.emplace_back(anchor,pin);
      const unsigned expected=view==retained ? anchor : (p.use_after ? anchor-1 : 0);
      check(p.uses.read()==expected,"evaluation count");
      check(p.sample.read()==(expected ? pin : 0u),"evaluated value");
      prev=anchor;
      wait();
    }
    const records three={{1,3},{2,7},{3,7}}, update={{2,7}};
    check(writes==(w ? update : records{}), "wrong anchored Write");
    check(configs==(view==transaction ? update : records{}), "missing or duplicated Config");
    check(reads==(view==retained ? three : records{}), "Read keys or values");
    if (view==retained && reads.size()==3) {
      records shifted=reads;
      shifted[2].first=shifted[1].first;
      check(shifted!=three && shifted[2].second==7, "accepted the last Read at g");
    }
    std::cout << name() << "  uses=" << p.uses << "  process Writes=" << writes.size()
              << "  Config=" << configs.size() << "  Reads=" << reads.size();
    for (auto r:reads) std::cout << "  " << " agh"[r.first] << "=" << r.second;
    std::cout << "\n";
    checked=true;
  }

  void trace(sc_trace_file *tf) {
    const std::string k=std::string(name())+".";
    sc_trace(tf,cfg,k+"cfg"); sc_trace(tf,pending,k+"pending");
    sc_trace(tf,pair1.vld,k+"vld"); sc_trace(tf,pair1.rdy,k+"rdy");
    sc_trace(tf,p.site,k+"site"); sc_trace(tf,p.sample,k+"sample"); sc_trace(tf,p.uses,k+"uses");
  }
};

int sc_main(int argc,char **argv) {
  simulation sim(argc,argv);
  Top a("modeled",retained,true,true), b("external",retained,false,true);
  Top c("used",transaction,false,true), d("unused",transaction,false,false);
  sim.bind(a); sim.bind(b); sim.bind(c); sim.bind(d);
  sim.start(); sc_start(11,SC_NS);
  return sim.result(a.checked && b.checked && c.checked && d.checked);
}
