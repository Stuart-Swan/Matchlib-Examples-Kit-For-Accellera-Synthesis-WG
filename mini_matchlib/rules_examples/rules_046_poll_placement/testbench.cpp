#include "dut.h"
#include "../rules_common/r2c_ledger.h"

// Only one within-cycle transition is possible in this suffix.
// The clock advance is excluded even when it is silent.
static bool quiescent(bool pending, bool selected_transfer) {
  return !(pending && !selected_transfer);
}

struct Top : sc_module {
  sc_in<bool> SC_NAMED(clk), SC_NAMED(rst_bar);
  msg_channel<word_t> SC_NAMED(empty), SC_NAMED(peer);
  sc_signal<unsigned> SC_NAMED(at_settle), SC_NAMED(at_poll), SC_NAMED(at_close);
  sc_signal<bool> SC_NAMED(quiet), SC_NAMED(close_emits);
  dut u;
  bool checked = false;
  unsigned received = 0;

  SC_HAS_PROCESS(Top);
  Top(sc_module_name name, bool together) : sc_module(name), u("u",together) {
    u.clk(clk); u.rst_bar(rst_bar); u.in1(empty); u.out1(peer);
#ifndef __SYNTHESIS__
    empty.disable_spawn_out();
#endif
    empty.vld = false; empty.dat = 0;
    SC_THREAD(sink); sensitive << clk.pos(); reset_signal_is(rst_bar,false);
    SC_THREAD(monitor); sensitive << clk.pos(); reset_signal_is(rst_bar,false);
  }

  void sink() {
    peer.reset_pop();
    wait();
    const word_t x = peer.pop();
    check(x==42, "bad peer byte");
    ++received;
  }

  void monitor() {
    wait(); wait();
    r2c_ledger c;
    unsigned failures = 0;
    for (unsigned e=1; e<=2; ++e) {
      const bool shared = fire(peer);
      const bool attempt = empty.rdy.read();
      check(shared==(u.with_transfer && e==1), "wrong independent transfer");
      check(attempt && !empty.vld && u.z.read()==7, "poll or snapshot changed");
      check(u.retired.read()==e-1, "fact present too early");
      r2c_cycle cycle(c,u.z.read().to_uint());
      at_settle = c.k;
      check(c.k==e-1, "SettlePoint changed the incoming ordinal");
      const bool q = quiescent(attempt,shared);
      quiet = q;
      check(q==(u.with_transfer && e==1), "within-cycle epsilon work misclassified");

      wait(100,SC_PS);
      check(u.retired.read()==e && !u.success, "false result missing at retirement");
      if (u.retired.read()==e && !u.success) ++failures;
      const bool early = cycle.step(shared);
      at_poll = c.k;
      check(early==(u.with_transfer && e==1), "wrong first qualifying step");
      check(c.k==((e==1 && !u.with_transfer) ? 0u : 1u), "wrong prefix after poll");
      check(quiescent(false,false), "clock advance counted as epsilon work");
      // The empty normalization here leaves the ledger at the poll cut.
      const bool late = cycle.step(false,true);
      at_close = c.k; close_emits = late;
      check(late==(e==1 && !u.with_transfer), "wrong close classification");
      check(c.k==1 && c.last==7 && failures==e, "duplicate emission or lost failure");
      std::cout << name() << " edge " << e << "   false F=" << failures
                << "   C=" << (early ? "poll+transfer" : late ? "close" : "stutter")
                << "   close=" << (late ? "observable" : "epsilon") << "\n";
      wait();
    }
    check(received==unsigned(u.with_transfer) && !empty.rdy && !fire(peer),
          "extra attempt or peer transfer");
    checked = true;
  }

  void trace(sc_trace_file *tf) {
    const std::string p = std::string(name())+".";
    trace_bus(tf,empty,p+"empty"); trace_bus(tf,peer,p+"peer");
    sc_trace(tf,u.z,p+"z"); sc_trace(tf,u.retired,p+"retired");
    sc_trace(tf,u.success,p+"success"); sc_trace(tf,quiet,p+"quiet_at_settle");
    sc_trace(tf,at_settle,p+"at_settle"); sc_trace(tf,at_poll,p+"at_poll");
    sc_trace(tf,at_close,p+"at_close"); sc_trace(tf,close_emits,p+"close_emits");
  }
};

int sc_main(int argc,char **argv) {
  simulation sim(argc,argv);
  Top alone("alone",false), shared("shared",true);
  sim.bind(alone); sim.bind(shared);
  sim.start(); sc_start(7,SC_NS);
  return sim.result(alone.checked && shared.checked);
}
