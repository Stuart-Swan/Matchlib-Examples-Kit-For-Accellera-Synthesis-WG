#include "dut.h"
#include "../rules_common/sim.h"
#include <vector>

struct Top : sc_module {
  sc_in<bool> SC_NAMED(clk), SC_NAMED(rst_bar);
  sc_signal<bool> SC_NAMED(local_reset);
  msg_channel<word_t> SC_NAMED(link);
  dut u;
  const bool offer;
  std::vector<unsigned> history;
  bool checked = false;
  enum event { miss=1, hit, reset, start, fresh_hit };

  SC_HAS_PROCESS(Top);
  Top(sc_module_name name,bool eligible,bool valid)
      : sc_module(name),u("u",eligible),offer(valid) {
    u.clk(clk); u.rst_bar(rst_bar); u.in1(link); u.local_reset(local_reset);
#ifndef __SYNTHESIS__
    link.disable_spawn_out();
#endif
    SC_THREAD(produce); sensitive << clk.pos(); reset_signal_is(rst_bar,false);
    SC_THREAD(monitor); sensitive << clk.pos(); reset_signal_is(rst_bar,false);
  }

  void produce() {
    local_reset = false; link.vld = false; link.dat = 0;
    wait(); wait();
    local_reset = true;
    link.vld = offer && u.decision_first;
    link.dat = 0x31;
    wait();
    local_reset = false; link.vld = false;
    wait();
    link.dat = 0x5a; link.vld = true;
    wait();
    link.vld = false;
  }

  void monitor() {
    wait(); wait();
    const bool eligible = u.decision_first;
    for (unsigned e=1; e<=5; ++e) {
      const bool boundary = local_reset.read();
      const unsigned id = u.pending.read();
      const bool commit = fire(link);
      check(boundary==(e==2) && id==(e==2 ? 1u : e==4 ? 2u : 0u), "call identity");
      check(link.rdy.read()==((e==2 && eligible) || e==4), "attempt eligibility");
      check(commit==((e==2 && eligible && offer) || e==4), "transfer priority");
      if (commit) check(link.dat.read()==(e==2 ? 0x31 : 0x5a), "transfer value");
      wait(100,SC_PS);
      const unsigned result = u.retired.read();
      check(result==((boundary && !eligible) ? 0u : id), "false return or missing decision");
      check(u.success.read()==commit && u.start.read()==(e==3), "outcome or START");
      check(u.sample.read()==(e>=4 ? 0x5a : 0), "old word escaped reset");
      // A completed decision precedes the affecting RESET. No result
      // exists for a canceled call, even if success reads as zero.
      if (result) history.push_back(result==2 ? fresh_hit : u.success ? hit : miss);
      if (boundary) history.push_back(reset);
      if (u.start.read()) history.push_back(start);
      if (e==2) {
        check(!u.pending.read(), "request survived RESET");
        check(history.size()==1+unsigned(eligible) && history.back()==reset,
              "wrong ending inventory");
      }
      wait();
    }
    std::vector<unsigned> expected{reset,start,fresh_hit};
    if (eligible) expected.insert(expected.begin(),offer ? hit : miss);
    check(history==expected, "ordered decision history");
    std::cout << name() << "   old result=" << (!eligible ? "absent" : offer ? "true" : "false")
              << "   RESET=2 START=3 fresh Pop(90)=4\n";
    checked = true;
  }

  void trace(sc_trace_file *tf) {
    const std::string p = std::string(name())+".";
    trace_bus(tf,link,p+"link"); sc_trace(tf,local_reset,p+"reset");
    sc_trace(tf,u.pending,p+"pending"); sc_trace(tf,u.retired,p+"retired");
    sc_trace(tf,u.success,p+"success"); sc_trace(tf,u.start,p+"start");
    sc_trace(tf,u.sample,p+"sample");
  }
};

int sc_main(int argc,char **argv) {
  simulation sim(argc,argv);
  Top failed("failed",true,false), canceled("canceled",false,false);
  Top delivered("delivered",true,true), suppressed("suppressed",false,true);
  sim.bind(failed); sim.bind(canceled); sim.bind(delivered); sim.bind(suppressed);
  sim.start(); sc_start(9,SC_NS);
  check(failed.history!=canceled.history && canceled.history==suppressed.history,
        "missing distinction between failure and cancellation");
  return sim.result(failed.checked && canceled.checked && delivered.checked && suppressed.checked);
}
