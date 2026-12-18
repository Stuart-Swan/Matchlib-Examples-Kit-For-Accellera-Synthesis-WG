#include "dut.h"
#include "../rules_common/sim.h"
#include <vector>

struct Top : sc_module {
  sc_in<bool> SC_NAMED(clk), SC_NAMED(rst_bar);
  sc_signal<bool> SC_NAMED(gate);
  sc_signal<unsigned> SC_NAMED(issue), SC_NAMED(fault);
  msg_channel<word_t> SC_NAMED(link);
  dut u;
  std::vector<unsigned> pins;
  bool checked = false;

  SC_HAS_PROCESS(Top);
  Top(sc_module_name name,mapping m) : sc_module(name),u("u",m) {
    u.clk(clk); u.rst_bar(rst_bar); u.gate(gate); u.out1(link);
#ifndef __SYNTHESIS__
    link.disable_spawn_in();
#endif
    SC_THREAD(peer); sensitive << clk.pos(); reset_signal_is(rst_bar,false);
    SC_THREAD(monitor); sensitive << clk.pos(); reset_signal_is(rst_bar,false);
  }

  void peer() {
    gate = false; link.rdy = false;
    wait();
    for (unsigned e=1; e<=6; ++e) {
      gate = (e==2 && u.form!=late_open) || e>=4;
      link.rdy = e>=3;
      wait();
    }
  }

  void monitor() {
    wait(); wait();
    unsigned first = 0, last = 0, bad = 0;
    const bool upstream = u.form==complement;
    for (unsigned e=1; e<=6; ++e) {
      const bool r = u.request.read(), m = u.mirror.read();
      const bool v = link.vld.read(), ready = link.rdy.read();
      pins.push_back(2*unsigned(v)+unsigned(ready));
      check(r==(upstream ? u.pending.read() : v), "wrong ownership decode");
      check(m==(ready && (!upstream || gate.read())), "wrong complementary signal");
      check((r && m)==fire(link), "two views disagree on transfer");
      if (upstream) check(v==(r && gate.read()), "incorrect downstream valid");
      if (r && !first) first = e;
      if (first && !last && !r && !bad) bad = e;
      if (r || v) check(link.dat.read()==42, "payload changed");
      if (fire(link)) {
        check(!last && first, "duplicate or unattributed transfer");
        last = e;
      }
      issue = first; fault = bad;
      wait(100,SC_PS);
      check(u.pending.read()==!last, "transfer did not retire exactly once");
      wait();
    }
    check(first==(upstream ? 1u : u.form==late_open ? 4u : 2u), "Issue placed at intention");
    check(last==(u.form==before_issue ? 3u : 4u), "wrong commit edge");
    check(bad==(u.form==withdraw ? 3u : 0u), "withdrawal verdict");
    std::cout << name() << "   Issue=" << first << "   Commit=" << last
              << "   withdrawal=" << bad << "\n";
    checked = true;
  }

  void trace(sc_trace_file *tf) {
    const std::string p = std::string(name())+".";
    trace_bus(tf,link,p+"link"); sc_trace(tf,gate,p+"gate");
    sc_trace(tf,u.pending,p+"pending"); sc_trace(tf,u.granted,p+"granted");
    sc_trace(tf,u.request,p+"request"); sc_trace(tf,u.mirror,p+"mirror");
    sc_trace(tf,issue,p+"issue"); sc_trace(tf,fault,p+"fault");
  }
};

int sc_main(int argc,char **argv) {
  simulation sim(argc,argv);
  Top a("gq1",complement), b("gq2",before_issue), c("bad",withdraw), d("late",late_open);
  sim.bind(a); sim.bind(b); sim.bind(c); sim.bind(d);
  sim.start(); sc_start(10,SC_NS);
  check(a.pins==c.pins && a.fault.read()!=c.fault.read(), "ownership contrast lost");
  return sim.result(a.checked && b.checked && c.checked && d.checked);
}
