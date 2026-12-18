#include "dut.h"
#include "../rules_common/sim.h"
#include <array>
#include <vector>

enum trial { reference_run, late_pop, omitted, reset_after, service_off, both };

struct Top : sc_module {
  sc_in<bool> SC_NAMED(clk), SC_NAMED(rst_bar);
  sc_signal<bool> SC_NAMED(local_bar), SC_NAMED(affected), SC_NAMED(site), SC_NAMED(enable);
  msg_channel<word_t> SC_NAMED(data), SC_NAMED(head), SC_NAMED(report);
  edge_fifo<2> SC_NAMED(q);
  dut model;
  const trial variant;
  bool checked=false;

  SC_HAS_PROCESS(Top);
  Top(sc_module_name name,trial v)
    : sc_module(name),model("model",v==reference_run,v==omitted),variant(v) {
    q.clk(clk); q.rst_bar(local_bar); q.put(data); q.get(head);
    model.clk(clk); model.rst_bar(local_bar); model.site(site); model.enable(enable);
    model.data(data); model.head(head); model.report(report);
#ifndef __SYNTHESIS__
    report.disable_spawn_in();     // R is actual testbench acceptance.
#endif
    SC_METHOD(reset_scope);
    sensitive << rst_bar << affected;
    SC_THREAD(environment);
    sensitive << clk.pos();
    reset_signal_is(rst_bar,false);
    SC_THREAD(monitor);
    sensitive << clk.pos();
    reset_signal_is(rst_bar,false);
  }

  void reset_scope() { local_bar=rst_bar && !affected; }

  void environment() {
    affected=false; report.rdy=false; site=false; enable=true;
    wait();
    for (int t=1; t<=6; ++t) {
      report.rdy=t>=4;
      site=t>=(variant==reference_run ? 2 : 6);
      if (t==5 && (variant==service_off || variant==both)) enable=false;
      if (t==6 && (variant==reset_after || variant==both)) affected=true;
      wait();
    }
  }

  using state=std::array<unsigned,14>;
  state snapshot() {
    return {{local_bar.read(),site.read(),enable.read(),report.rdy.read(),q.used.read(),
             q.data[0].read().to_uint(),q.data[1].read().to_uint(),model.sent.read(),
             model.retired.read(),model.value.read().to_uint(),data.vld.read(),
             data.dat.read().to_uint(),report.vld.read(),report.dat.read().to_uint()}};
  }

  void monitor() {
    wait(); wait();
    const bool ref=variant==reference_run;
    const bool reset=variant==reset_after || variant==both;
    const bool stop=variant==service_off || variant==both;
    const int expected_d=ref ? 2 : variant==late_pop ? 6 : 0;
    // Whole units P0, P1, D0, A. A is one rendezvous accepted by the TB.
    enum bits { P0=1, P1=2, D0=4, A=8, W=15 };
    std::vector<unsigned> prefixes(1,0);
    unsigned seen=0;
    int accept=0, pop=0, full=0;
    bool service_r=true, service_w=true, lost=false;
    for (int t=1;t<=10;++t) {
      const state before=snapshot();
      if (!accept) service_r &= enable.read();
      if (!full) service_w &= enable.read();
      if (!local_bar && seen!=W) lost=true;
      check(local_bar.read()==!(reset && t>=6),"reset duration");
      check(fire(data)==(t==1 || t==(ref ? 3 : 2)),"FIFO Push edge");
      if (fire(data)) {
        check(data.dat.read()==(t==1 ? 10 : 11),"Push payload");
        seen|=t==1 ? P0 : P1;
      }
      check(fire(head)==(t==expected_d),"D0 edge");
      if (fire(head)) {
        check(!pop && head.dat.read()==10,"D0 identity");
        pop=t; seen|=D0;
      }
      check(report.vld.read()==(t>=(ref ? 4 : 3) && t<=4),"report offer");
      check(fire(report)==(t==4),"testbench acceptance");
      if (fire(report)) {
        check(!accept && report.dat.read()==99 && (seen&(P0|P1))==(P0|P1),"acceptance identity");
        accept=t; seen|=A;
      }
      if (seen==W && !full) full=t;
      prefixes.push_back(seen);
      wait(100,SC_PS);
      check(q.used.read()==((reset && t>=6) ? 0u :
            unsigned(bool(seen&P0))+unsigned(bool(seen&P1))-unsigned(bool(seen&D0))),"inventory");
      if (pop) check(model.retired && model.value.read()==10,"lost D0 return");
      if (t>=9) check(before==snapshot(),"no fixed continuation");
      wait();
    }
    // The environment has stopped changing its signals. The writer has
    // finished or is in permanent reset. The receiver repeats one clock
    // step. With the verified fixed point no missing D0 can appear later.
    check(accept==4 && full==(ref ? 4 : expected_d),"first R or W prefix");
    check(prefixes[4]==unsigned(ref ? W : P0|P1|A),"membership at R");
    check(service_r && service_w==!stop && lost==reset,"service or protection");
    const bool scope_r=service_r && !accept;
    const bool scope_w=service_w && !full;
    check(!scope_r && scope_w==(variant==omitted || variant==reset_after),
          "wrong progress domain");
    // Classify all listed cuts with their complete execution, including
    // the empty one. Protection does not filter the progress domain.
    unsigned selected=0, before_accept=0, after_accept=0;
    for (unsigned cut:prefixes) {
      if (!scope_w) continue;
      ++selected;
      if (cut&A) ++after_accept;
      else ++before_accept;
      check(cut!=W,"completed witness in noncompletion domain");
    }
    const bool all_cuts=variant==omitted || variant==reset_after;
    check(before_accept==(all_cuts ? 4u : 0u) && after_accept==(all_cuts ? 7u : 0u),
          "omitted pre-acceptance or post-acceptance cuts");
    std::cout << name() << "  R=" << accept << "  D0=" << pop << "  W=" << full
              << " (0 absent)  sampled FW3 cuts=" << selected
              << "  lost obligation=" << lost << "\n";
    checked=true;
  }

  void trace(sc_trace_file *tf) {
    const std::string p=std::string(name())+".";
    trace_bus(tf,data,p+"data"); trace_bus(tf,head,p+"head"); trace_bus(tf,report,p+"report");
    sc_trace(tf,local_bar,p+"local_bar"); sc_trace(tf,enable,p+"enable");
    sc_trace(tf,site,p+"site"); sc_trace(tf,q.used,p+"used");
    sc_trace(tf,model.retired,p+"retired"); sc_trace(tf,model.sent,p+"sent");
  }
};

int sc_main(int argc,char **argv) {
  simulation sim(argc,argv);
  Top a("witness",reference_run), b("late",late_pop), c("missing",omitted);
  Top d("discard",reset_after), e("off",service_off), f("discard_off",both);
  sim.bind(a); sim.bind(b); sim.bind(c); sim.bind(d); sim.bind(e); sim.bind(f);
  sim.start(); sc_start(16,SC_NS);
  return sim.result(a.checked && b.checked && c.checked && d.checked && e.checked && f.checked);
}
