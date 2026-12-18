#include "dut.h"
#include "../rules_common/sim.h"
#include <vector>

enum disposition { keep, reset_only, deliver };

struct Top : sc_module {
  sc_in<bool> SC_NAMED(clk), SC_NAMED(rst_bar);
  sc_signal<bool> SC_NAMED(local_bar), SC_NAMED(reset_event);
  sc_signal<bool> SC_NAMED(silent), SC_NAMED(hidden_silent), SC_NAMED(same_history);
  sc_signal<unsigned> SC_NAMED(groups);
  dut u{"u"};
  const disposition mode;
  bool checked = false;
  unsigned changes = 0, first_change = 0;

  SC_HAS_PROCESS(Top);
  Top(sc_module_name name,disposition m) : sc_module(name),mode(m) {
    u.clk(clk); u.rst_bar(local_bar);
#ifndef __SYNTHESIS__
    u.put.disable_spawn_out(); u.get.disable_spawn_in();
#endif
    SC_THREAD(control); sensitive << clk.pos(); reset_signal_is(rst_bar,false);
    SC_THREAD(source); sensitive << clk.pos(); reset_signal_is(local_bar,false);
    SC_THREAD(sink); sensitive << clk.pos(); reset_signal_is(local_bar,false);
    SC_THREAD(monitor); sensitive << clk.pos(); reset_signal_is(rst_bar,false);
  }

  void control() {
    local_bar = false; wait();
    // RESET on entry, then hold. The history monitor stays outside.
    for (unsigned e=1; ; ++e) {
      local_bar = !(mode==reset_only && e>=6);
      wait();
    }
  }

  void source() {
    u.put.vld = false; u.put.dat = 0; wait();
    u.put.vld = true; u.put.dat = 33;
    do { wait(); } while (!u.put.rdy.read());
    u.put.vld = false;
    while (true) wait();
  }

  void sink() {
    u.get.rdy = false; wait();
    if (mode==deliver) {
      wait(6);
      u.get.rdy = true;
      do { wait(); } while (!u.get.vld.read());
      u.get.rdy = false;
    }
    while (true) wait();
  }

  void monitor() {
    reset_event = false; groups = 0; silent = true;
    hidden_silent = true; same_history = false;
    wait(); wait();
    bool was_active = false;
    // One occurrence per key. +33 is admission, -33 delivery, 0 RESET.
    std::vector<int> history, at_cut;
    for (unsigned e=1; e<=10; ++e) {
      const bool reset = was_active && !local_bar.read();
      was_active = local_bar.read();
      const bool p=fire(u.put), m=fire(u.move), d=fire(u.get);
      check(p==(e==2) && m==(e==3), "admission or atomic move");
      check(reset==(mode==reset_only && e==6), "reset entry or hold");
      check(d==(mode==deliver && e==8), "delivery");
      if (p) history.push_back(u.put.dat.read().to_int());
      if (m) check(u.move.dat.read()==33, "move data");
      if (d) history.push_back(-u.get.dat.read().to_int());
      if (reset) {
        check(u.b.used.read()==1 && !p && !d && !m, "reset must cancel one stored item");
        history.push_back(0);
      }

      // RESET is a retained group outside the message alphabet.
      // The selected staging action is erased by the outer projection.
      const bool no_sigma = !p && !m && !d;
      const bool no_outer_messages = !p && !d;
      if (e==2) at_cut = history;
      const bool unchanged = history==at_cut;
      if (e>2 && !unchanged && !first_change) first_change = e;
      if (e>2 && (d || reset)) ++changes;
      silent = no_sigma; hidden_silent = no_outer_messages; reset_event = reset;
      same_history = e>=2 && unchanged; groups = unsigned(history.size());
      if (e==3) check(!no_sigma && no_outer_messages && unchanged, "erased movement");
      if (reset) check(no_sigma && !unchanged, "silent reset must change history");
      wait(100,SC_PS);
      check(u.a.used.read()==unsigned(e==2), "ingress occupancy");
      const bool resident = e>=3 && !(mode==reset_only && e>=6) && !(mode==deliver && e>=8);
      check(u.b.used.read()==unsigned(resident), "held word lifetime");
      if (resident) check(u.b.data[0].read()==33, "stored payload changed");
      wait();
    }
    check(at_cut==std::vector<int>{33}, "cut inventory");
    if (mode!=keep) at_cut.push_back(mode==reset_only ? 0 : -33);
    check(history==at_cut && changes==unsigned(mode!=keep), "outer records");
    check(first_change==(mode==reset_only ? 6u : mode==deliver ? 8u : 0u), "tail extension");
    std::cout << name() << "   first outer change after 2=" << first_change
              << " final groups=" << history.size() << "\n";
    checked = true;
  }

  void trace(sc_trace_file *tf) {
    const std::string p=std::string(name())+".";
    trace_bus(tf,u.put,p+"put"); trace_bus(tf,u.move,p+"move"); trace_bus(tf,u.get,p+"get");
    sc_trace(tf,local_bar,p+"local_bar"); sc_trace(tf,reset_event,p+"reset_event");
    sc_trace(tf,u.a.used,p+"a"); sc_trace(tf,u.b.used,p+"b");
    sc_trace(tf,silent,p+"silent"); sc_trace(tf,hidden_silent,p+"hidden_silent");
    sc_trace(tf,groups,p+"groups"); sc_trace(tf,same_history,p+"same_history");
  }
};

int sc_main(int argc,char **argv) {
  simulation sim(argc,argv);
  Top a("held",keep), b("reset",reset_only), c("late",deliver);
  sim.bind(a); sim.bind(b); sim.bind(c); sim.start(); sc_start(16,SC_NS);
  return sim.result(a.checked && b.checked && c.checked);
}
