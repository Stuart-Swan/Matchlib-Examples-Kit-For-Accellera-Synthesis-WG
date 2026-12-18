#include "dut.h"
#include "../rules_common/sim.h"
#include <random>
#include <vector>

struct Top : sc_module {
  sc_in<bool> SC_NAMED(clk), SC_NAMED(rst_bar);
  msg_channel<word_t> SC_NAMED(commands), SC_NAMED(grants);
  sc_signal<unsigned> SC_NAMED(edge), SC_NAMED(return_edge), SC_NAMED(draw);
  sc_signal<bool> SC_NAMED(missed);
  dut u;
  const bool timed;
  const unsigned expected_grant;
  std::vector<unsigned> transcript;
  bool checked = false;

  SC_HAS_PROCESS(Top);
  Top(sc_module_name name,unsigned latency,bool use_time,unsigned expected)
    : sc_module(name),u("u",latency),timed(use_time),expected_grant(expected) {
    u.clk(clk); u.rst_bar(rst_bar); u.commands(commands); u.grants(grants);
    SC_THREAD(clock_count); sensitive << clk.pos(); reset_signal_is(rst_bar,false);
    SC_THREAD(driver); sensitive << clk.pos(); reset_signal_is(rst_bar,false);
    SC_THREAD(monitor); sensitive << clk.pos(); reset_signal_is(rst_bar,false);
  }

  void clock_count() {
    edge = 0; wait();
    for (unsigned t=1; ; ++t) { edge = t; wait(); }
  }

  void driver() {
    commands.reset_push(); grants.reset_pop();
    return_edge = 0; missed = false; draw = 0;
    std::minstd_rand rng(17);
    wait();
    commands.push(4*(rng()%16)+2);            // Only IRQ_b is asserted.
    const word_t granted = grants.pop();
    return_edge = edge.read();
    const bool late = edge.read()>4;
    missed = late;
    const unsigned random_part = rng()%64;
    draw = random_part;
    const unsigned recovery = timed && late ? 128 : 0;
    // Choose from the actual grant and the bound clock policy.
    commands.push(recovery + (granted==2 ? random_part : 64));
  }

  void monitor() {
    wait(); wait();
    const unsigned second = timed && expected_grant>4 ? 131 : 3;
    for (unsigned e=1; e<=10; ++e) {
      check(edge.read()==e, "testbench edge count");
      check(fire(commands)==(e==1 || e==expected_grant+1), "command transfer");
      check(fire(grants)==(e==expected_grant), "grant transfer");
      if (fire(commands)) {
        check(commands.dat.read()==(e==1 ? 62u : second), "driver response");
        transcript.push_back(commands.dat.read().to_uint());
      }
      if (fire(grants)) {
        check(grants.dat.read()==2, "wrong IRQ selection");
        transcript.push_back(grants.dat.read().to_uint());
      }
      wait(100,SC_PS);
      check(u.request.read()==62, "first command not consumed");
      check(return_edge.read()==(e>=expected_grant ? expected_grant : 0u), "return timing");
      check(draw.read()==(e>=expected_grant ? 3u : 0u), "random stream");
      check(missed.read()==(e>=expected_grant && expected_grant>4), "deadline at return");
      check(u.done.read()==(e>expected_grant), "second command not consumed");
      if (u.done.read()) check(u.followup.read()==second, "wrong command in DUT");
      wait();
    }
    check(transcript==std::vector<unsigned>{62,2,second}, "occurrence ledger");
    std::cout << name() << "   grant=2 edge=" << return_edge.read()
              << " late=" << missed.read() << " draw=" << draw.read()
              << " next=" << u.followup.read() << "\n";
    checked = true;
  }

  void trace(sc_trace_file *tf) {
    const std::string p=std::string(name())+".";
    trace_bus(tf,commands,p+"commands"); trace_bus(tf,grants,p+"grants");
    sc_trace(tf,return_edge,p+"return_edge"); sc_trace(tf,draw,p+"draw");
    sc_trace(tf,missed,p+"missed"); sc_trace(tf,u.done,p+"done");
    sc_trace(tf,u.followup,p+"followup"); sc_trace(tf,u.request,p+"request");
  }
};

int sc_main(int argc,char **argv) {
  simulation sim(argc,argv);
  Top a("fast",1,true,3), b("slow",4,true,6);
  Top c("event_fast",1,false,3), d("event_slow",4,false,6);
  sim.bind(a); sim.bind(b); sim.bind(c); sim.bind(d); sim.start(); sc_start(16,SC_NS);
  if (a.checked && b.checked && c.checked && d.checked) {
    check(a.transcript[1]==b.transcript[1] && a.missed.read()!=b.missed.read(),
          "grant observation hid no deadline difference");
    check(a.transcript!=b.transcript && a.draw.read()==b.draw.read(),
          "shared seed unexpectedly sufficient");
    check(c.transcript==d.transcript && c.missed.read()!=d.missed.read(),
          "event-based control");
    check(a.transcript.back()!=b.u.followup.read(), "copied response would have passed");
  }
  return sim.result(a.checked && b.checked && c.checked && d.checked);
}
