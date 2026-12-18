#include "dut.h"
#include "../rules_common/sim.h"
#include <vector>

struct Top : sc_module {
  sc_in<bool> SC_NAMED(clk), SC_NAMED(rst_bar);
  sync_channel<> SC_NAMED(g);
  sc_signal<bool> SC_NAMED(restart), SC_NAMED(other_reset);
  sc_signal<unsigned> SC_NAMED(counter);
  sc_signal<word_t> SC_NAMED(seen);
  dut writer;
  const int peer, expected;
  const bool affects_writer, affects_other;
  bool checked=false;

  SC_HAS_PROCESS(Top);
  Top(sc_module_name name,int ready,bool local,bool remote,bool eligible,int write_edge)
    : sc_module(name), writer("writer",eligible), peer(ready), expected(write_edge),
      affects_writer(local), affects_other(remote) {
    writer.clk(clk); writer.rst_bar(rst_bar); writer.restart(restart); writer.anchor(g);
    SC_THREAD(stimulus);
    sensitive << clk.pos();
    reset_signal_is(rst_bar,false);
    SC_THREAD(sample);
    sensitive << clk.pos();
    reset_signal_is(rst_bar,false);
    SC_THREAD(monitor);
    sensitive << clk.pos();
    reset_signal_is(rst_bar,false);
  }

  void stimulus() {
    restart=false; other_reset=false; g.rdy=false;
    wait();
    for (int t=1; t<=9; ++t) {
      restart=affects_writer && t==4;
      other_reset=affects_other && t==4;
      // A reset-only edge cancels both pending sync endpoints.
      g.rdy=t==peer && !(affects_writer && !writer.eligible && t==4);
      wait();
    }
  }

  void sample() {
    seen=0; counter=0;
    wait();
    while (true) {
      wait();
      seen=writer.link.read();               // Independent receiver
      counter=other_reset ? 0 : counter.read()+1;
    }
  }

  void monitor() {
    wait(); wait();
    std::vector<unsigned> history;
    unsigned held=9;
    for (int t=1; t<=8; ++t) {
      const bool local=affects_writer && t==4;
      const bool old_live=t>=2 && (!expected || t<=expected) && !(affects_writer && t>4);
      check(restart.read()==local && other_reset.read()==(affects_other && t==4),"reset scope");
      check(writer.live.read()==old_live,"pending lifetime");
      if (old_live) check(writer.pending.read()==29,"overwritten Write revived");
      check(g.vld.read()==(old_live && (!local || writer.eligible)),"sync offer");
      const bool commit=g.vld && g.rdy;
      check(commit==(t==expected),"anchor completion");
      const unsigned now=t==expected ? 29u : held;
      check(writer.held.read()==held && writer.link.read()==now,"old or settled value");
      if (commit) history.push_back(writer.link.read().to_uint());
      if (local) held=0;
      else held=now;
      wait(100,SC_PS);
      check(seen.read()==now,"receiver sampled the wrong drive");
      check(writer.held.read()==held,"retained value after edge");
      check(writer.start.read()==(affects_writer && t==5),"fresh START");
      check((counter.read()==0)==(affects_other && t==4),"unrelated reset");
      if (affects_writer && t>=4) check(!writer.live && !writer.pending.read(),"stale Write");
      if (t==4)
        std::cout << name() << "  edge 4 sample=" << seen << "  held=" << writer.held
                  << "  Writes so far=" << history.size() << "\n";
      wait();
    }
    check(history==(expected ? std::vector<unsigned>{29} : std::vector<unsigned>{}),
          "wrong ending history");
    check(writer.live.read()==(!affects_writer && !expected),"prefix disposition");
    std::cout << name() << "  anchored Writes=" << history.size()
              << "  still pending=" << writer.live << "\n";
    checked=true;
  }

  void trace(sc_trace_file *tf) {
    const std::string p=std::string(name())+".";
    sc_trace(tf,restart,p+"restart"); sc_trace(tf,other_reset,p+"other_reset");
    sc_trace(tf,counter,p+"counter"); sc_trace(tf,writer.start,p+"start");
    sc_trace(tf,g.rdy,p+"ready"); sc_trace(tf,g.vld,p+"valid");
    sc_trace(tf,writer.live,p+"live"); sc_trace(tf,writer.pending,p+"pending");
    sc_trace(tf,writer.held,p+"held"); sc_trace(tf,writer.link,p+"link");
    sc_trace(tf,seen,p+"seen");
  }
};

int sc_main(int argc,char **argv) {
  simulation sim(argc,argv);
  // Peer edge, local reset, other reset, transfer-first eligibility, Write edge.
  Top a("open",0,false,false,false,0), b("cancel",4,true,false,false,0);
  Top c("earlier",3,true,false,false,3), d("tied",4,true,false,true,4);
  Top e("remote",6,false,true,false,6), f("unmatched",0,true,false,true,0);
  sim.bind(a); sim.bind(b); sim.bind(c); sim.bind(d); sim.bind(e); sim.bind(f);
  sim.start(); sc_start(12,SC_NS);
  return sim.result(a.checked && b.checked && c.checked && d.checked && e.checked && f.checked);
}
