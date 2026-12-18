#include "dut.h"
#include "../rules_common/sim.h"
#include <vector>

struct Top : sc_module {
  sc_in<bool> SC_NAMED(clk), SC_NAMED(rst_bar);
  msg_channel<word_t> SC_NAMED(a), SC_NAMED(b);
  sc_signal<unsigned> SC_NAMED(first_mask), SC_NAMED(cut_count);
  dut u;
  const bool no_a;
  std::vector<unsigned> cuts;
  bool checked = false, legal = true;

  SC_HAS_PROCESS(Top);
  Top(sc_module_name name,schedule s,bool miss=false)
    : sc_module(name),u("u",s),no_a(miss) {
    u.clk(clk); u.rst_bar(rst_bar); u.a(a); u.b(b);
    SC_THREAD(source_a); sensitive << clk.pos(); reset_signal_is(rst_bar,false);
    SC_THREAD(source_b); sensitive << clk.pos(); reset_signal_is(rst_bar,false);
    SC_METHOD(issue); sensitive << a.rdy << b.rdy;
    SC_THREAD(monitor); sensitive << clk.pos(); reset_signal_is(rst_bar,false);
  }

  void source_a() { a.reset_push(); wait(); wait(3); if (!no_a) a.push(11); }
  void source_b() { b.reset_push(); wait(); wait(3); b.push(22); }

  // Ready is the explicitly attributed request on each of these inputs.
  // One SystemC signal-update phase is one Issue cut in this model.
  void issue() {
    const unsigned mask = unsigned(a.rdy.read()) + 2*unsigned(b.rdy.read());
    if (!mask) return;
    if (cuts.empty()) first_mask = mask;
    cuts.push_back(mask);
    cut_count = cuts.size();
    if ((mask & 2) && !(mask & 1)) legal = false;
  }

  void monitor() {
    wait(); wait();
    for (unsigned e=1; e<=6; ++e) {
      check(a.rdy.read()==(e==4) && b.rdy.read()==(e==4), "wrong Issue cycle");
      check(fire(a)==(e==4 && !no_a) && fire(b)==(e==4), "pin transfers");
      if (e==4) check(!cuts.empty() && cuts.back()==3, "incomplete final Issue set");
      wait(100,SC_PS);
      check(u.decided.read()==(e<4 ? 0u : no_a ? 2u : 3u), "decision inventory");
      check(u.x.read()==((e<4 || no_a) ? 0 : 11) && u.y.read()==(e<4 ? 0 : 22),
            "operands");
      wait();
    }
    const std::vector<unsigned> expected = u.how==batch ? std::vector<unsigned>{3}
        : u.how==ordered ? std::vector<unsigned>{1,3} : std::vector<unsigned>{2,3};
    check(cuts==expected, "missing or invented intermediate cut");
    check(legal==(u.how!=reversed), "Issue prefix verdict");
    std::cout << name() << "   masks";
    for (auto c:cuts) std::cout << " " << c;
    std::cout << "   hits=" << u.decided.read() << "   prefix legal=" << legal << "\n";
    checked = true;
  }

  void trace(sc_trace_file *tf) {
    const std::string p = std::string(name())+".";
    trace_bus(tf,a,p+"a"); trace_bus(tf,b,p+"b");
    sc_trace(tf,first_mask,p+"first_mask"); sc_trace(tf,cut_count,p+"cut_count");
    sc_trace(tf,u.decided,p+"hits"); sc_trace(tf,u.x,p+"x"); sc_trace(tf,u.y,p+"y");
  }
};

int sc_main(int argc,char **argv) {
  simulation sim(argc,argv);
  Top good("ordered",ordered), bad("reversed",reversed), both("batch",batch);
  Top miss("miss",ordered,true), late("miss_reversed",reversed,true);
  sim.bind(good); sim.bind(bad); sim.bind(both); sim.bind(miss); sim.bind(late);
  sim.start(); sc_start(10,SC_NS);
  // The same ordered run is permitted by both menus. Check the mode
  // restriction over *all* alternatives in each finite menu.
  const bool restricted = good.legal && both.legal;
  const bool permissive = restricted && bad.legal;
  check(good.legal && restricted && !permissive, "mode exclusion lost");
  check(miss.legal && !late.legal, "erased failed A from Issue order");
  return sim.result(good.checked && bad.checked && both.checked && miss.checked && late.checked);
}
