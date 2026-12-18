#include "dut.h"
#include "../rules_common/sim.h"

struct Top : sc_module {
  sc_in<bool> SC_NAMED(clk), SC_NAMED(rst_bar);
  sc_signal<word_t> SC_NAMED(i1), SC_NAMED(o1);
  msg_channel<word_t> SC_NAMED(report);
  dut u;
  unsigned received=0;
  bool checked=false;

  SC_HAS_PROCESS(Top);
  Top(sc_module_name name,loop_kind k) : sc_module(name),u("u",k) {
    u.clk(clk); u.rst_bar(rst_bar); u.i1(i1); u.o1(o1); u.report(report);
    SC_THREAD(stim); sensitive << clk.pos(); reset_signal_is(rst_bar,false);
    SC_THREAD(sink); sensitive << clk.pos(); reset_signal_is(rst_bar,false);
    SC_THREAD(monitor); sensitive << clk.pos(); reset_signal_is(rst_bar,false);
  }

  void stim() {
    i1=0; wait();
    for (unsigned i=0;i<10;++i) { i1=5+i; wait(); }
  }
  void sink() { report.reset_pop(); wait(); received=report.pop().to_uint(); }

  void monitor() {
    const loop_kind k=u.kind;
    const bool short_run=k==original || k==hoisted;
    const bool body_wait=k==per_iteration;
    const unsigned close=short_run ? 2 : 11;
    const unsigned last=body_wait || k==resample ? 126 : 45;
    const unsigned products[]={0,6,14,24,36,50,66,84,104,126};
    unsigned first_bad=0, previous=0, changes=0;
    wait(); wait();
    for (unsigned e=1;e<=14;++e) {
      const unsigned n=e<=10 ? e : 10;
      check(i1.read()==4+n, "stimulus ramp");
      const unsigned actual=o1.read().to_uint();
      if (actual!=previous) ++changes;
      previous=actual;
      // Independent output oracle for each declared source contract.
      unsigned required=e<close ? 0 : 45;
      if (body_wait && e>=2) required=products[e<11 ? e-2 : 9];
      if (!first_bad && actual!=required) first_bad=e;
      if (k==leak && e>=2 && e<close) check(actual==5*(e-2), "intermediate control");
      else check(actual==(e<close ? required : last), "sample at edge");
      check(fire(report)==(e==close+1), "report transfer");
      if (fire(report)) check(report.dat.read()==last, "final result");
      wait(100,SC_PS);
      check(u.reads.read()==(k==original ? 10 : body_wait || k==resample ? n : 1),
            "physical read count");
      check(u.writes.read()==(k==original ? 10 : body_wait || k==leak ? n : unsigned(k==hoisted || n==10)),
            "physical write count");
      wait();
    }
    check(received==last && changes==(body_wait || k==leak ? 9u : 1u), "output sequence");
    check(first_bad==(k==leak ? 3u : k==resample ? 11u : 0u), "unexpected first divergence");
    std::cout << name() << "   close=" << close << " result=" << received
              << " changes=" << changes << " first divergence=" << first_bad << "\n";
    checked=true;
  }

  void trace(sc_trace_file *tf) {
    const std::string p=std::string(name())+".";
    sc_trace(tf,i1,p+"i1"); sc_trace(tf,o1,p+"o1");
    sc_trace(tf,u.reads,p+"reads"); sc_trace(tf,u.writes,p+"writes");
    trace_bus(tf,report,p+"report");
  }
};

int sc_main(int argc,char **argv) {
  simulation sim(argc,argv);
  Top a("raw",original), b("once",hoisted), c("steps",per_iteration);
  Top d("private_result",held_result), e("exposed",leak), f("fresh",resample);
  Top* trials[]={&a,&b,&c,&d,&e,&f};
  for (auto t:trials) sim.bind(*t);
  sim.start(); sc_start(18,SC_NS);
  bool ok=true;
  for (auto t:trials) ok &= t->checked;
  return sim.result(ok);
}
