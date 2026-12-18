#include "dut.h"
#include "../rules_common/sim.h"

struct Top : sc_module {
  sc_in<bool> SC_NAMED(clk), SC_NAMED(rst_bar);
  sc_signal<bool> SC_NAMED(competing);
  sc_signal<unsigned> SC_NAMED(first_fault);
  msg_channel<word_t> SC_NAMED(put), SC_NAMED(get);
  sync_channel<> SC_NAMED(barrier);
  edge_fifo<1> fifo{"fifo"};
  dut u;
  unsigned push = 0, sync = 0, bad = 0;
  bool checked = false;

  SC_HAS_PROCESS(Top);
  Top(sc_module_name name,profile m) : sc_module(name),u("u",m) {
    fifo.clk(clk); fifo.rst_bar(rst_bar); fifo.put(put); fifo.get(get);
    u.clk(clk); u.rst_bar(rst_bar); u.put(put); u.s(barrier); u.competing(competing);
#ifndef __SYNTHESIS__
    get.disable_spawn_in();
#endif
    SC_THREAD(environment); sensitive << clk.pos(); reset_signal_is(rst_bar,false);
    SC_THREAD(peer); sensitive << clk.pos(); reset_signal_is(rst_bar,false);
    SC_THREAD(monitor); sensitive << clk.pos(); reset_signal_is(rst_bar,false);
  }

  void environment() {
    competing = false; get.rdy = false;
    wait();
    for (unsigned e=1; e<=7; ++e) {
      competing = (u.mode==wait_grant || u.mode==guess_grant) && e==3;
      get.rdy = e==2 || e==6;
      wait();
    }
  }

  void peer() {
    barrier.reset_push();
    wait(); wait();
    barrier.sync_write();
  }

  void monitor() {
    wait(); wait();
    bool blocked = false, old_prep = false;
    const bool gated = u.mode==wait_grant || u.mode==guess_grant;
    const unsigned expected_s = u.mode==wait_grant ? 5 : u.mode==defer_prep ? 4 : 3;
    for (unsigned e=1; e<=7; ++e) {
      const bool req = u.target.read();
      const bool commit = req && fire(put);
      const bool sync_fire = barrier.rdy && barrier.vld;
      check(req==(e>=2 && e<=(gated ? 4u : 3u)), "pending Push request");
      check(u.grant.read()!=competing.read(), "grant decode");
      check(put.vld.read()==(e==1 || (req && !competing.read())), "gate mapping");
      check(fire(get)==(e==2 || e==6), "wrong Pop edge");
      if (fire(get)) check(get.dat.read()==(e==2 ? 17 : 42), "wrong FIFO head");
      check(barrier.vld.read()==(e>=2 && e<=expected_s), "peer did not hold its offer");
      check(barrier.rdy.read()==(e==expected_s), "first offer timing");
      // The preceding snapshot still governs preparation in this window.
      if (blocked && u.prep.read() && !old_prep && !bad) bad = e;
      if (commit) {
        check(!push && put.dat.read()==42, "duplicate or wrong Push");
        push = e;
      }
      if (sync_fire) {
        check(!sync && u.prep.read(), "duplicate or unprepared sync");
        sync = e;                     // A sampled overlap cannot be vetoed.
        if (!push && !bad) bad = e;
      }
      first_fault = bad;
      old_prep = u.prep.read();
      blocked = req && !commit;
      wait(100,SC_PS);
      check(u.done.read()==bool(sync) && u.retired.read()==bool(push), "lost sampled action");
      wait();
    }
    check(push==(gated ? 4u : 3u) && sync==expected_s, "wrong commit inventory");
    const bool invalid = u.mode==late_prep || u.mode==guess_grant;
    check(bad==(invalid ? 3u : 0u), "preparation or fence diagnosis");
    std::cout << name() << "   Push=" << push << " sync=" << sync << "   first fault=" << bad << "\n";
    checked = true;
  }

  void trace(sc_trace_file *tf) {
    const std::string p = std::string(name())+".";
    trace_bus(tf,put,p+"put"); trace_bus(tf,get,p+"get");
    sc_trace(tf,u.target,p+"request"); sc_trace(tf,u.prep,p+"prep");
    sc_trace(tf,u.grant,p+"grant"); sc_trace(tf,u.retired,p+"retired");
    sc_trace(tf,barrier.rdy,p+"rdy"); sc_trace(tf,barrier.vld,p+"vld");
    sc_trace(tf,u.done,p+"done"); sc_trace(tf,first_fault,p+"fault");
  }
};

int sc_main(int argc,char **argv) {
  simulation sim(argc,argv);
  Top a("prepared",prepared), b("defer",defer_prep), c("late",late_prep);
  Top d("wait_grant",wait_grant), f("guess",guess_grant);
  sim.bind(a); sim.bind(b); sim.bind(c); sim.bind(d); sim.bind(f);
  sim.start(); sc_start(12,SC_NS);
  check(a.push==c.push && a.sync==c.sync && a.bad!=c.bad, "preparation distinction lost");
  return sim.result(a.checked && b.checked && c.checked && d.checked && f.checked);
}
