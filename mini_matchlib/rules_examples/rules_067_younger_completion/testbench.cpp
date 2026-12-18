#include "dut.h"
#include "../rules_common/sim.h"

struct Top : sc_module {
  sc_in<bool> SC_NAMED(clk), SC_NAMED(rst_bar);
  msg_channel<word_t> SC_NAMED(a), SC_NAMED(b), SC_NAMED(out);
  sc_signal<unsigned> SC_NAMED(fault);
  sc_signal<bool> SC_NAMED(restricted);
  dut u;
  bool checked = false, received = false;
  unsigned result = 0, bad = 0;

  SC_HAS_PROCESS(Top);
  Top(sc_module_name name,allocation m) : sc_module(name),u("u",m) {
    u.clk(clk); u.rst_bar(rst_bar); u.a(a); u.b(b); u.report(out);
#ifndef __SYNTHESIS__
    a.disable_spawn_in(); b.disable_spawn_in();
#endif
    SC_THREAD(sinks); sensitive << clk.pos(); reset_signal_is(rst_bar,false);
    SC_THREAD(receiver); sensitive << clk.pos(); reset_signal_is(rst_bar,false);
    SC_THREAD(monitor); sensitive << clk.pos(); reset_signal_is(rst_bar,false);
  }

  void sinks() {
    a.rdy = false; b.rdy = false;
    wait();
    for (unsigned e=1; e<=8; ++e) {
      a.rdy = e==5; b.rdy = e==3;
      wait();
    }
  }

  void receiver() {
    out.reset_pop();
    wait();
    result = out.pop().to_uint(); received = true;
  }

  void monitor() {
    restricted = false; fault = 0;
    wait(); wait();
    const word_t saved = u.live.read();
    const unsigned who = u.owner.read();
    check(saved==40 && who==1, "wrong initial live operand");
    bool a_done = false, b_done = false;
    for (unsigned e=1; e<=8; ++e) {
      check(a.vld.read()==!a_done && b.vld.read()==!b_done, "request persistence");
      if (!a_done) check(a.dat.read()==11, "older payload changed");
      if (!b_done) check(b.dat.read()==40, "younger payload changed");
      check(fire(b)==(e==3) && fire(a)==(e==5), "lost or extra transfer");
      // The already-issued younger B cannot displace the minimum A.
      const bool block = !a_done ? !a.rdy.read() : !b_done && !b.rdy.read();
      check(block==(e<5), "wrong L2 status");
      check(restricted.read()==(e>=2 && e<=5), "wrong active window");
      if (fire(b)) check(restricted.read() && block, "B did not complete under block");
      restricted = block;
      a_done |= fire(a); b_done |= fire(b);
      check(fire(out)==(e==6) && out.vld.read()==(e==6), "report launch");
      wait(100,SC_PS);
      check(u.younger.read()==(b_done ? 40 : 0), "younger state not updated");
      if (!bad && (u.live.read()!=saved || u.owner.read()!=who)) bad = e;
      fault = bad;
      check(u.evaluated.read()==(a_done && b_done), "evaluation before release or late");
      if (u.evaluated.read()) {
        const bool valid_use = u.used.read()==saved && u.used_owner.read()==who;
        check(valid_use==(u.mode==separate), "subsequent use diagnosis");
        check(u.used.read()==(u.mode==overwrite_value ? 41 : 40), "wrong operand used");
        check(u.used_owner.read()==(u.mode==overwrite_owner ? 2u : 1u), "wrong writer used");
      }
      wait();
    }
    check(bad==(u.mode==separate ? 0u : 3u), "first clobber");
    check(received && result==(u.mode==overwrite_value ? 43u : 42u), "report value");
    std::cout << name() << "   B=3 A=5   first fault=" << bad
              << "   used owner=" << u.used_owner.read() << " result=" << result << "\n";
    checked = true;
  }

  void trace(sc_trace_file *tf) {
    const std::string p = std::string(name())+".";
    trace_bus(tf,a,p+"a"); trace_bus(tf,b,p+"b"); trace_bus(tf,out,p+"out");
    sc_trace(tf,u.live,p+"live"); sc_trace(tf,u.owner,p+"owner");
    sc_trace(tf,u.younger,p+"younger"); sc_trace(tf,u.evaluated,p+"evaluated");
    sc_trace(tf,u.used,p+"used"); sc_trace(tf,u.used_owner,p+"used_owner");
    sc_trace(tf,restricted,p+"restricted"); sc_trace(tf,fault,p+"fault");
  }
};

int sc_main(int argc,char **argv) {
  simulation sim(argc,argv);
  Top a("safe",separate), b("value",overwrite_value), c("tag",overwrite_owner);
  sim.bind(a); sim.bind(b); sim.bind(c); sim.start(); sc_start(14,SC_NS);
  check(a.result==c.result && a.bad!=c.bad, "equal-value ownership control");
  return sim.result(a.checked && b.checked && c.checked);
}
