#include "dut.h"
#include "../rules_common/sim.h"
#include <array>
#include <vector>

enum scenario { partial, together, glitch, unused };
using record = std::array<unsigned,4>; // reader, epoch, anchor edge, value

struct Top : sc_module {
  sc_in<bool> SC_NAMED(clk), SC_NAMED(rst_bar);
  sc_signal<bool> SC_NAMED(rp), SC_NAMED(rq), SC_NAMED(up), SC_NAMED(uq);
  sc_signal<word_t> SC_NAMED(cfg);
  sc_signal<unsigned> SC_NAMED(violation), SC_NAMED(keys);
  msg_channel<word_t> SC_NAMED(report);
  reader p{"p"}, q{"q"};
  const scenario mode;
  unsigned result = 0;
  bool checked = false;

  SC_HAS_PROCESS(Top);
  Top(sc_module_name name,scenario m) : sc_module(name),mode(m) {
    p.clk(clk); p.rst_bar(rst_bar); p.clear(rp); p.use(up); p.cfg(cfg);
    q.clk(clk); q.rst_bar(rst_bar); q.clear(rq); q.use(uq); q.cfg(cfg);
    SC_THREAD(environment); sensitive << clk.pos(); reset_signal_is(rst_bar,false);
    SC_THREAD(pack); sensitive << clk.pos(); reset_signal_is(rst_bar,false);
    SC_THREAD(sink); sensitive << clk.pos(); reset_signal_is(rst_bar,false);
    SC_THREAD(monitor); sensitive << clk.pos(); reset_signal_is(rst_bar,false);
  }

  void environment() {
    cfg = 7; rp = false; rq = false; up = false; uq = false;
    wait(); wait();
    up = true; uq = true;
    wait();
    up = false; uq = false; rp = true; rq = mode==together;
    wait();
    rp = false; rq = false;
    if (mode==together || mode==glitch) cfg = 9;
    wait();
    if (mode==glitch) cfg = 7;
    wait();
    up = mode!=unused; uq = true;
    wait();
    up = false; uq = false;
  }

  void pack() {
    report.reset_push();
    wait(); wait(7);
    report.push(word_t(16*p.value.read().to_uint()+q.value.read().to_uint()));
  }

  void sink() {
    report.reset_pop();
    wait();
    result = report.pop().to_uint();
  }

  void monitor() {
    wait(); wait();
    std::vector<record> history;
    bool live[2] = {};
    unsigned epoch[2] = {}, bound[2] = {}, fault = 0;
    reader *owners[] = {&p,&q};
    const bool both = mode==together;
    const unsigned last = both ? 9 : 7;
    const unsigned packed = (mode==unused ? 0 : last*16)+last;
    for (unsigned e=1; e<=9; ++e) {
      const unsigned pin = cfg.read().to_uint();
      const bool clear[] = {rp.read(),rq.read()};
      check(fire(report)==(e==8), "wrong result edge");
      if (fire(report)) check(report.dat.read()==packed, "wrong packed operands");
      wait(100,SC_PS);
      for (unsigned j=0; j<2; ++j) {
        reader& r = *owners[j];
        const bool affected = j==0 || both;
        check(clear[j]==(affected && e==3), "reader reset scope");
        check(r.start.read()==(affected && e==4), "fresh START");
        check(r.anchor.read()==(e==1 || (affected && e==5)), "missing or extra anchor");
        if (clear[j]) { live[j] = false; ++epoch[j]; }
        if (live[j] && pin!=bound[j] && !fault) {
          check(j==1, "the retired binding was still checked");
          fault = e;
        }
        if (r.anchor.read()) {
          history.push_back({{j,epoch[j],e,pin}});
          bound[j] = pin;
          live[j] = true;
        }
        const bool use = e==2 || (e==6 && (j==1 || mode!=unused));
        check(r.evaluated.read()==use, "wrong physical use");
        if (use) check(live[j] && r.value.read()==bound[j], "unbound or incorrect operand");
      }
      keys = history.size(); violation = fault;
      check(fault==((mode==glitch && e>=4) ? 4u : 0u), "wrong stability verdict");
      wait();
    }
    std::vector<record> expected{{{0,0,1,7}},{{1,0,1,7}},{{0,1,5,last}}};
    if (both) expected.push_back({{1,1,5,9}});
    check(history==expected && result==packed, "reader keys or sampled results changed");
    std::cout << name() << "   keys=" << history.size() << "   output=" << result
              << "   first invalid pin edge=" << fault << "\n";
    checked = true;
  }

  void trace(sc_trace_file *tf) {
    const std::string k = std::string(name())+".";
    sc_trace(tf,cfg,k+"cfg"); sc_trace(tf,rp,k+"rp"); sc_trace(tf,rq,k+"rq");
    for (auto r : {&p,&q}) {
      const std::string s = k+r->basename()+".";
      sc_trace(tf,r->anchor,s+"anchor"); sc_trace(tf,r->start,s+"start");
      sc_trace(tf,r->evaluated,s+"use"); sc_trace(tf,r->value,s+"value");
    }
    sc_trace(tf,violation,k+"violation"); sc_trace(tf,keys,k+"keys");
    trace_bus(tf,report,k+"report");
  }
};

int sc_main(int argc,char **argv) {
  simulation sim(argc,argv);
  Top a("partial",partial), b("together",together), c("glitch",glitch), d("unused",unused);
  sim.bind(a); sim.bind(b); sim.bind(c); sim.bind(d);
  sim.start(); sc_start(13,SC_NS);
  check(a.result==c.result && a.violation.read()!=c.violation.read(), "undetected pin change");
  return sim.result(a.checked && b.checked && c.checked && d.checked);
}
