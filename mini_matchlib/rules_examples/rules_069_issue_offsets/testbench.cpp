#include "dut.h"
#include "../rules_common/sim.h"

struct Top : sc_module {
  sc_in<bool> SC_NAMED(clk), SC_NAMED(rst_bar);
  msg_channel<word_t> SC_NAMED(a), SC_NAMED(b);
  sc_signal<unsigned> SC_NAMED(fault), SC_NAMED(transferred);
  dut u;
  bool checked = false;

  SC_HAS_PROCESS(Top);
  Top(sc_module_name name,unsigned ii,bool scalar)
    : sc_module(name),u("u",ii,scalar) {
    u.clk(clk); u.rst_bar(rst_bar); u.a(a); u.b(b);
#ifndef __SYNTHESIS__
    a.disable_spawn_in(); b.disable_spawn_in();
#endif
    SC_THREAD(ready); sensitive << clk.pos(); reset_signal_is(rst_bar,false);
    SC_THREAD(monitor); sensitive << clk.pos(); reset_signal_is(rst_bar,false);
  }

  void ready() {
    a.rdy = false; b.rdy = false;
    wait();
    a.rdy = true; b.rdy = true;
  }

  unsigned identify(const msg_channel<word_t>& bus,bool second) {
    if (!fire(bus)) return 0;
    const unsigned token[] = {10,11,20,21};
    for (unsigned k=0; k<4; ++k) {
      if (bus.dat.read()!=token[k]) continue;
      check(second==(!u.scalar && k%2==1), "wrong physical endpoint");
      return 1u<<k;
    }
    check(false,"unrecognized transaction");
    return 0;
  }

  void monitor() {
    fault = 0; transferred = 0;
    wait(); wait();
    const bool collision = u.scalar && u.ii==2;
    const unsigned golden[][7] = {{1,0,6,0,8,0,0},{1,0,2,4,0,8,0}};
    unsigned issued = 0, completed = 0, bad = 0;
    for (unsigned e=1; e<=7; ++e) {
      const unsigned now = u.claims.read();
      check(now==golden[u.ii-2][e-1], "fixed offset schedule");
      check(!(issued & now), "repeated claim");
      issued |= now;
      // Every atomic update must leave a prefix of the source sequence.
      check((issued & (issued+1))==0, "claim without predecessor at cut");
      check(a.rdy.read() && b.rdy.read(), "unexpected backpressure");
      const unsigned physical = identify(a,false) | identify(b,true);
      check(!(completed & physical), "duplicate transfer");
      completed |= physical;
      // With always-ready peers every physical assertion also transfers.
      // A dropped token leaves a detectable hole when token 21 appears.
      const bool hole = (completed & (completed+1))!=0;
      check(hole==(collision && e>=5), "physical prefix diagnosis");
      transferred = physical;
      // Compare the two middle Issues on the same endpoint, separately
      // from the inventory of real, uniquely attributable transfers.
      const bool strict_failure = u.scalar && (now & (now-1))!=0;
      check(strict_failure==(collision && e==3), "strict order diagnostic");
      check((physical!=now)==strict_failure, "owner-to-pin mismatch");
      if (strict_failure) {
        check(physical==2 && now==6, "wrong collision winner");
        if (!bad) bad = e;
      }
      fault = bad;
      wait();
    }
    check(issued==15 && completed==(collision ? 11u : 15u), "wrong occurrence inventory");
    check(bad==(collision ? 3u : 0u), "first invalid proposal");
    std::cout << name() << "   II=" << u.ii << "   middle edges=3," << 1+u.ii
              << "   transfers=" << (completed==15 ? 4 : 3)
              << "   first fault=" << bad << "\n";
    checked = true;
  }

  void trace(sc_trace_file *tf) {
    const std::string p = std::string(name())+".";
    trace_bus(tf,a,p+"a"); trace_bus(tf,b,p+"b");
    sc_trace(tf,u.claims,p+"claims"); sc_trace(tf,transferred,p+"transferred");
    sc_trace(tf,fault,p+"fault");
  }
};

int sc_main(int argc,char **argv) {
  simulation sim(argc,argv);
  Top a("split2",2,false), b("scalar2",2,true), c("split3",3,false), d("scalar3",3,true);
  sim.bind(a); sim.bind(b); sim.bind(c); sim.bind(d); sim.start(); sc_start(13,SC_NS);
  return sim.result(a.checked && b.checked && c.checked && d.checked);
}
