#include "dut.h"
#include "../rules_common/sim.h"
#include <vector>

struct Top : sc_module {
  sc_in<bool> SC_NAMED(clk), SC_NAMED(rst_bar);
  sc_signal<bool> SC_NAMED(gate);
  msg_channel<word_t> SC_NAMED(a), SC_NAMED(b);
  msg_channel<pair_t> SC_NAMED(out1);
  dut u{"u"};
  producer pa{"pa",true}, pb{"pb",false};
  bool checked = false;

  SC_CTOR(Top) {
    u.clk(clk); u.rst_bar(rst_bar); u.gate(gate); u.a(a); u.b(b); u.out1(out1);
    pa.clk(clk); pa.rst_bar(rst_bar); pa.out1(a);
    pb.clk(clk); pb.rst_bar(rst_bar); pb.out1(b);
#ifndef __SYNTHESIS__
    out1.disable_spawn_in();
#endif
    SC_THREAD(drive); sensitive << clk.pos(); reset_signal_is(rst_bar,false);
    SC_THREAD(monitor); sensitive << clk.pos(); reset_signal_is(rst_bar,false);
  }

  void drive() {
    gate = false; out1.rdy = false;
    wait();
    for (unsigned e=1; e<=8; ++e) {
      gate = e!=4;
      out1.rdy = e==3 || e==7;
      wait();
    }
  }

  void monitor() {
    wait(); wait();
    const unsigned av[] = {3,4,6,8,8,8,0,0}, bv[] = {0,5,7,9,0,11,0,0};
    const unsigned na[] = {1,2,3,3,3,4,4,4}, nb[] = {0,1,2,3,3,4,4,4};
    const unsigned ra[] = {0,1,0,0,0,1,0,0}, rb[] = {1,1,0,0,1,1,0,0};
    std::vector<unsigned> joined, drained;
    for (unsigned e=1; e<=8; ++e) {
      const unsigned i = e-1;
      check(a.vld.read()==bool(av[i]) && b.vld.read()==bool(bv[i]), "attempt sequence");
      if (a.vld) check(a.dat.read()==av[i], "wrong A descriptor");
      if (b.vld) check(b.dat.read()==bv[i], "wrong B descriptor");
      check(a.rdy.read()==bool(ra[i]) && b.rdy.read()==bool(rb[i]), "idle or active ready");
      const bool fire_a = fire(a), fire_b = fire(b);
      check(fire_a==fire_b && fire_a==u.join.read() && fire_a==(e==2 || e==6),
            "partial, suppressed or added join");
      check(fire(out1)==(e==3 || e==7), "wrong drain");
      if (fire_a) joined.push_back((av[i]<<8) | bv[i]);
      if (fire(out1)) drained.push_back(out1.dat.read().to_uint());
      wait(100,SC_PS);
      check(pa.returns.read()==na[i] && pb.returns.read()==nb[i], "wrong return identities");
      check(pa.hits.read()==(e<2 ? 0u : e<6 ? 2u : 10u) &&
            pb.hits.read()==(e<2 ? 0u : e<6 ? 1u : 9u), "original poll outcomes changed");
      check(unsigned(u.full.read())==joined.size()-drained.size(), "slot counted twice");
      if (u.full.read()) check(!joined.empty() && u.d.read()==joined.back(), "packed pair");
      std::cout << "edge " << e << "   ready=" << ra[i] << rb[i] << "   join=" << fire_a
                << "   returns=" << pa.returns.read() << "/" << pb.returns.read() << "\n";
      wait();
    }
    check(joined==std::vector<unsigned>({0x0405,0x080b}) && drained==joined, "pair history");
    checked = true;
  }

  void trace(sc_trace_file *tf) {
    const std::string p = std::string(name())+".";
    trace_bus(tf,a,p+"a"); trace_bus(tf,b,p+"b"); trace_bus(tf,out1,p+"out1");
    sc_trace(tf,gate,p+"gate"); sc_trace(tf,u.join,p+"join");
    sc_trace(tf,u.full,p+"full"); sc_trace(tf,u.d,p+"d");
    for (auto source : {&pa,&pb}) {
      const std::string s = p+source->basename()+".";
      sc_trace(tf,source->returns,s+"returns"); sc_trace(tf,source->hits,s+"hits");
    }
  }
};

int sc_main(int argc,char **argv) {
  simulation sim(argc,argv);
  Top trial("trial");
  sim.bind(trial); sim.start(); sc_start(13,SC_NS);
  return sim.result(trial.checked);
}
