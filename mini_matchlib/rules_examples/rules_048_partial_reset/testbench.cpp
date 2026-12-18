#include "dut.h"
#include "../rules_common/r2c_ledger.h"
#include "../rules_common/small_order.h"

struct Top : sc_module {
  sc_in<bool> SC_NAMED(clk), SC_NAMED(rst_bar);
  sc_signal<bool> SC_NAMED(reset_a), SC_NAMED(seen_a), SC_NAMED(on_reset_b);
  sc_signal<unsigned> SC_NAMED(ka), SC_NAMED(kb), SC_NAMED(key_a);
  msg_channel<word_t> SC_NAMED(report);
  dut u{"u"};
  unsigned result = 0;
  bool checked = false;

  SC_CTOR(Top) {
    u.clk(clk); u.rst_bar(rst_bar); u.reset_a(reset_a); u.report(report);
    SC_THREAD(stimulus); sensitive << clk.pos(); reset_signal_is(rst_bar,false);
    SC_THREAD(sink); sensitive << clk.pos(); reset_signal_is(rst_bar,false);
    SC_THREAD(monitor); sensitive << clk.pos(); reset_signal_is(rst_bar,false);
  }

  void stimulus() {
    reset_a = false;
    wait(); wait();
    reset_a = true;
    wait(2);
    reset_a = false;
  }

  void sink() {
    report.reset_pop();
    wait();
    result = report.pop().to_uint();
  }

  void monitor() {
    wait(); wait();
    r2c_ledger a, b;
    small_order order;
    const unsigned a_count[] = {1,2,2,3,3}, b_count[] = {1,2,2,2,3};
    const unsigned b_value[] = {3,9,9,9,11};
    unsigned ending_value = 0, ending_epoch = 0;
    for (unsigned e=1; e<=5; ++e) {
      const bool reset = u.enter.read();
      const bool active = !u.held.read() || !reset_a.read();
      check(reset==(e==2) && active==(e!=3), "wrong reset occurrence or hold");
      check(u.a.read()==(e==1 ? 1 : 5) && u.b.read()==b_value[e-1],
            "settled island outputs changed");
      check(!fire(report), "unexpected early transfer");
      r2c_cycle x(a,u.a.read().to_uint(),active), y(b,u.b.read().to_uint());
      bool xa = false, yb = false;
      if (reset) {
        xa = x.step(true);
        yb = y.step(true);
        check(xa && yb && a.k==2 && b.k==2 && a.seen && a.epoch==0,
              "missing ending or unaffected record on RESET");
        ending_value = a.last; ending_epoch = a.epoch;
        order.commit(1); order.commit(8);  // A2 and B2
        order.commit(2); order.link(1,2);  // A2 must precede RESET
        a.restart(e);
        check(!a.seen && a.k==2 && b.seen && b.last==9, "reset damaged a ledger");
      }
      on_reset_b = yb;
      const bool late_a = x.step(false,true), late_b = y.step(false,true);
      check(!reset || (!late_a && !late_b), "record delayed until after RESET");
      if (late_a && a.epoch) {
        check(a.last==ending_value && ending_epoch==0 && a.epoch==2,
              "repeated vector lost its epoch provenance");
        order.commit(4); order.link(2,4); order.link(1,4);
      }
      ka = a.k; kb = b.k; key_a = a.epoch; seen_a = a.seen;
      check(a.k==a_count[e-1] && b.k==b_count[e-1], "ordinal sequence changed");
      check(a.seen==(e==1 || e>=4) && a.epoch==(e==1 ? 0u : 2u) &&
            b.epoch==0 && b.seen && b.last==b_value[e-1], "wrong restart scope");
      std::cout << "edge " << e << "   A=" << a.k << " B=" << b.k
                << "   A seen=" << a.seen << " key=" << a.epoch
                << (reset ? "   A2 before RESET, B2 independent" : "") << "\n";
      wait(100,SC_PS);
      check(u.ticks.read()==e, "island B stopped during hold");
      wait();
    }
    order.close();
    check(order.ideals(10)==std::set<unsigned>({0,2,8,10}), "ordered RESET and B2");
    check(order.ideals(5)==std::set<unsigned>({0,1,5}), "lost order across restart");
    check(order.ideals(15).size()==8, "wrong joint order");
    check(fire(report) && report.dat.read()==41, "B missed a sample");
    wait();
    check(result==41 && !fire(report), "B checksum did not arrive exactly once");
    checked = true;
  }

  void trace(sc_trace_file *tf) {
    const std::string p = std::string(name())+".";
    trace_bus(tf,report,p+"report");
    sc_trace(tf,reset_a,p+"reset_a"); sc_trace(tf,u.enter,p+"enter");
    sc_trace(tf,u.held,p+"held"); sc_trace(tf,u.ticks,p+"ticks");
    sc_trace(tf,u.a,p+"a"); sc_trace(tf,u.b,p+"b");
    sc_trace(tf,ka,p+"ka"); sc_trace(tf,kb,p+"kb");
    sc_trace(tf,key_a,p+"key_a"); sc_trace(tf,seen_a,p+"seen_a");
    sc_trace(tf,on_reset_b,p+"on_reset_b");
  }
};

int sc_main(int argc,char **argv) {
  simulation sim(argc,argv);
  Top trial("trial");
  sim.bind(trial); sim.start(); sc_start(11,SC_NS);
  return sim.result(trial.checked);
}
