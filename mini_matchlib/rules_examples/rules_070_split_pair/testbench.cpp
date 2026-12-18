#include "dut.h"
#include "../rules_common/sim.h"

struct Top : sc_module {
  sc_in<bool> SC_NAMED(clk), SC_NAMED(rst_bar);
  sc_signal<bool> SC_NAMED(guard);
  sc_signal<unsigned> SC_NAMED(outstanding), SC_NAMED(fault);
  msg_channel<word_t> SC_NAMED(pa), SC_NAMED(pb), SC_NAMED(a), SC_NAMED(b);
  msg_channel<pair_t> SC_NAMED(result);
  dut u{"u"};
  a_fifo fa;
  edge_fifo<> fb{"fb"};
  const unsigned arrival, opens;
  unsigned bad = 0, answer = 0;
  bool received = false, checked = false;

  SC_HAS_PROCESS(Top);
  Top(sc_module_name name,unsigned b_edge,unsigned guard_edge,bool early=false)
    : sc_module(name),fa("fa",early),arrival(b_edge),opens(guard_edge) {
    fa.clk(clk); fa.rst_bar(rst_bar); fa.held(u.held); fa.put(pa); fa.head(a);
    fb.clk(clk); fb.rst_bar(rst_bar); fb.put(pb); fb.get(b);
    u.clk(clk); u.rst_bar(rst_bar); u.a(a); u.b(b); u.guard(guard); u.result(result);
    SC_THREAD(source_a); sensitive << clk.pos(); reset_signal_is(rst_bar,false);
    SC_THREAD(source_b); sensitive << clk.pos(); reset_signal_is(rst_bar,false);
    SC_THREAD(gate); sensitive << clk.pos(); reset_signal_is(rst_bar,false);
    SC_THREAD(sink); sensitive << clk.pos(); reset_signal_is(rst_bar,false);
    SC_THREAD(monitor); sensitive << clk.pos(); reset_signal_is(rst_bar,false);
  }

  void source_a() {
    pa.reset_push(); wait();
    pa.push(0x12);
    pa.push(0x56);                           // Probe for premature credit.
  }

  void source_b() {
    pb.reset_push(); wait();
    if (arrival>1) wait(arrival-1);
    pb.push(0x34);
  }

  void gate() {
    guard = false; wait();
    if (opens>1) wait(opens-1);
    guard = true;
  }

  void sink() {
    result.reset_pop(); wait();
    answer = result.pop().to_uint(); received = true;
  }

  void monitor() {
    outstanding = 0; fault = 0;
    wait(); wait();
    const unsigned retire = opens>arrival+1 ? opens : arrival+1;
    const unsigned refill = fa.early_credit ? 3 : retire+1;
    const bool split = retire>2;
    unsigned pushes = 0, pops = 0;
    for (unsigned e=1; e<=10; ++e) {
      const bool read_a = fire(a), read_b = fire(b);
      const bool joint = u.joint.read(), capture = u.capture.read();
      check(u.pending.read()==(e<=retire), "both requests must stay pending");
      check(pa.vld.read()==(e<=refill), "withdrawn credit probe");
      if (pa.vld.read()) check(pa.dat.read()==(e==1 ? 0x12 : 0x56), "A offer");
      check(fire(pa)==(e==1 || e==refill), "A admission");
      check(fire(pb)==(e==arrival), "B admission");
      check(read_a==(e==2) && read_b==(e==retire), "missing or repeated physical read");
      if (read_a) check(a.dat.read()==0x12, "wrong A ordinal");
      if (read_b) check(b.dat.read()==0x34, "wrong B ordinal");
      check(capture==(split && e==2) && joint==(e==retire), "capture or joint selection");
      check(capture==(read_a && !read_b), "capture overlap");
      check(joint==read_b && (!joint || (guard.read() && (read_a!=u.held.read()))),
            "joint must consume exactly one A source");
      // Charge on ingress. Only a process-facing joint Pop releases it.
      if (pa.rdy.read() && pushes>pops && !bad) bad = e;
      if (fire(pa)) ++pushes;
      if (joint) ++pops;
      check(pushes>=pops, "credit underflow");
      outstanding = pushes-pops; fault = bad;
      check(fire(result)==(e==retire+1), "result timing");
      if (fire(result)) check(result.dat.read()==0x1234, "wrong pair");
      wait(100,SC_PS);
      check(u.held.read()==(split && e>=2 && e<retire), "reserved-slot lifetime");
      if (u.held.read()) check(u.slot.read()==0x12, "captured item changed");
      check(pushes-pops==unsigned(fa.full.read())+unsigned(u.held.read()), "A inventory");
      check((pushes-pops>1)==(fa.early_credit && e>=3 && e<retire), "credit limit");
      check(fb.used.read()==unsigned(e>=arrival && e<retire), "B inventory");
      wait();
    }
    check(bad==(fa.early_credit ? 3u : 0u), "first unauthorized credit");
    check(received && answer==0x1234 && pushes==2 && pops==1, "end inventory");
    check(fa.full.read() && fa.data.read()==0x56, "second A word lost");
    std::cout << name() << "   capture=" << (split ? 2 : 0) << " joint=" << retire
              << " second A=" << refill << " first fault=" << bad << " result=" << answer << "\n";
    checked = true;
  }

  void trace(sc_trace_file *tf) {
    const std::string p = std::string(name())+".";
    trace_bus(tf,pa,p+"pa"); trace_bus(tf,pb,p+"pb");
    trace_bus(tf,a,p+"a"); trace_bus(tf,b,p+"b"); trace_bus(tf,result,p+"result");
    sc_trace(tf,guard,p+"guard"); sc_trace(tf,u.pending,p+"pending");
    sc_trace(tf,u.held,p+"held"); sc_trace(tf,u.slot,p+"slot");
    sc_trace(tf,u.capture,p+"capture"); sc_trace(tf,u.joint,p+"joint");
    sc_trace(tf,fa.full,p+"full"); sc_trace(tf,outstanding,p+"outstanding");
    sc_trace(tf,fault,p+"fault");
  }
};

int sc_main(int argc,char **argv) {
  simulation sim(argc,argv);
  Top a("late",5,1), b("coincident",1,1), c("guarded",1,5), d("early",5,1,true);
  sim.bind(a); sim.bind(b); sim.bind(c); sim.bind(d); sim.start(); sc_start(16,SC_NS);
  check(a.answer==d.answer && a.bad!=d.bad, "equal-result credit control");
  return sim.result(a.checked && b.checked && c.checked && d.checked);
}
