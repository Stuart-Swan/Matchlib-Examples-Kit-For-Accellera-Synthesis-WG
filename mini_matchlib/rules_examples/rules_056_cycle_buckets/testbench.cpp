#include "dut.h"
#include "../rules_common/sim.h"
#include <algorithm>
#include <array>
#include <utility>
#include <vector>

using event_t = std::pair<char,unsigned>;
using bucket = std::vector<event_t>;
using trace_t = std::array<bucket,4>;

struct Top : sc_module {
  sc_in<bool> SC_NAMED(clk), SC_NAMED(rst_bar);
  msg_channel<word_t> SC_NAMED(in1), SC_NAMED(data), SC_NAMED(mark);
  dut u;
  const unsigned expected;
  trace_t history;
  unsigned got_data = 0, got_mark = 0;
  bool checked = false;

  SC_HAS_PROCESS(Top);
  Top(sc_module_name name,dut::resolution choice,unsigned edge)
    : sc_module(name),u("u",choice),expected(edge) {
    u.clk(clk); u.rst_bar(rst_bar); u.in1(in1); u.data(data); u.mark(mark);
    SC_THREAD(source); sensitive << clk.pos(); reset_signal_is(rst_bar,false);
    SC_THREAD(sink); sensitive << clk.pos(); reset_signal_is(rst_bar,false);
    SC_THREAD(tag_sink); sensitive << clk.pos(); reset_signal_is(rst_bar,false);
    SC_THREAD(monitor); sensitive << clk.pos(); reset_signal_is(rst_bar,false);
  }

  void source() { in1.reset_push(); wait(); in1.push(42); }
  void sink() { data.reset_pop(); wait(); while (true) got_data = data.pop().to_uint(); }
  void tag_sink() { mark.reset_pop(); wait(); while (true) got_mark = mark.pop().to_uint(); }

  void monitor() {
    wait(); wait();
    for (unsigned e=1; e<=4; ++e) {
      check(data.rdy.read() && mark.rdy.read(), "sink stimulus must stay high");
      check(fire(in1)==(e==1), "stimulus changed");
      check(fire(data)==(e==expected) && fire(mark)==(e==2), "wrong output cycle");
      if (e==1) check(!u.delayed && u.saved.read()==0 && in1.dat.read()==42,
                      "initial conditions");
      if (fire(data)) history[e-1].emplace_back('D',data.dat.read().to_uint());
      if (fire(mark)) history[e-1].emplace_back('M',mark.dat.read().to_uint());
      // Check the safety condition on every completed prefix independently.
      if (fire(data)) check(u.saved.read()==42 && data.dat.read()==u.saved.read(),
                            "data did not come from the captured input");
      if (fire(mark)) check(mark.dat.read()==7, "marker value");
      wait(100,SC_PS);
      check(u.saved.read()==42 && u.delayed.read()==(expected==3), "resolution or capture");
      wait();
    }
    check(got_data==42 && got_mark==7, "consumer history");
    checked = true;
  }

  void trace(sc_trace_file *tf) {
    const std::string p = std::string(name())+".";
    trace_bus(tf,in1,p+"in1"); trace_bus(tf,data,p+"data"); trace_bus(tf,mark,p+"mark");
    sc_trace(tf,u.saved,p+"saved"); sc_trace(tf,u.delayed,p+"delayed");
  }
};

// The channels are independent and each can transfer once per edge.
// Ignore reporting order within a bucket, keeping all empty buckets.
static unsigned first_difference(trace_t a,trace_t b) {
  for (unsigned i=0; i<a.size(); ++i) {
    std::sort(a[i].begin(),a[i].end());
    std::sort(b[i].begin(),b[i].end());
    if (a[i]!=b[i]) return i+1;
  }
  return 0;
}
static bucket untimed(const trace_t& h) {
  bucket b;
  for (const auto& row:h) b.insert(b.end(),row.begin(),row.end());
  std::sort(b.begin(),b.end());
  return b;
}

int sc_main(int argc,char **argv) {
  simulation sim(argc,argv);
  Top a("early",[](){return false;},2), b("late",[](){return true;},3);
  sim.bind(a); sim.bind(b); sim.start(); sc_start(9,SC_NS);
  auto reordered = a.history;
  std::reverse(reordered[1].begin(),reordered[1].end());
  check(first_difference(a.history,reordered)==0, "incidental order changed a bucket");
  check(untimed(a.history)==untimed(b.history), "untimed outputs differ");
  const unsigned bad = first_difference(a.history,b.history);
  check(bad==2, "missed cycle-sensitive difference");
  std::cout << "D(42) on 2 or 3, M(7) on 2. First differing bucket=" << bad << "\n";
  return sim.result(a.checked && b.checked);
}
