#include "dut.h"
#include "../rules_common/sim.h"

// Evaluate the two original clauses and a DIFFERENT, bounded contract.
// A partial record that has not reached its deadline is still open.
enum verdict { open_prefix, met, missed };
verdict first_two(unsigned opportunities,unsigned seen) {
  if (opportunities<2) return open_prefix;
  return seen==3 ? met : missed;
}

struct Top : sc_module {
  sc_in<bool> SC_NAMED(clk), SC_NAMED(rst_bar);
  sc_signal<bool> SC_NAMED(mode_b);
  sc_signal<unsigned> SC_NAMED(possible), SC_NAMED(cover);
  msg_channel<word_t> SC_NAMED(a), SC_NAMED(b), SC_NAMED(out);
  dut u{"u"};
  const bool start_b, rotate;
  unsigned received=0, acceptance=0;
  bool checked=false;

  SC_HAS_PROCESS(Top);
  Top(sc_module_name name,bool b_first,bool toggle)
     : sc_module(name),start_b(b_first),rotate(toggle) {
    u.clk(clk); u.rst_bar(rst_bar); u.mode_b(mode_b); u.a(a); u.b(b); u.result(out);
#ifndef __SYNTHESIS__
    a.disable_spawn_out(); b.disable_spawn_out();
#endif
    SC_THREAD(service); sensitive << clk.pos(); reset_signal_is(rst_bar,false);
    SC_THREAD(send); sensitive << clk.pos(); reset_signal_is(rst_bar,false);
    SC_THREAD(sink); sensitive << clk.pos(); reset_signal_is(rst_bar,false);
    SC_THREAD(monitor); sensitive << clk.pos(); reset_signal_is(rst_bar,false);
  }

  void service() {
    mode_b=start_b; wait();
    while (true) {
      wait();
      if (rotate) mode_b=!mode_b.read();
    }
  }
  void send() {
    a.vld=false; b.vld=false; a.dat=0; b.dat=0; wait();
    a.vld=true; b.vld=true; a.dat=17; b.dat=25;
    while (true) {
      wait();
      if (a.rdy.read()) a.vld=false;
      if (b.rdy.read()) b.vld=false;
    }
  }
  void sink() { out.reset_pop(); wait(); received=out.pop().to_uint(); }

  void monitor() {
    possible=3; cover=0; wait(); wait();
    unsigned always=3, seen=0, taken=0;
    for (unsigned e=1;e<=8;++e) {
      const bool is_b=mode_b.read();
      const unsigned grant=is_b ? 2 : 1;
      check(is_b==(start_b!=(rotate && e%2==0)), "service mode");
      always&=grant;
      if (e<=2) seen|=grant;
      possible=always; cover=first_two(e,seen);
      check(!((always&1) && (always&2)), "incompatible clauses admitted");
      check(a.vld.read()==!(taken&1) && b.vld.read()==!(taken&2), "request stability");
      check(a.dat.read()==17 && b.dat.read()==25, "payload stability");
      check(fire(a)==(!is_b && !(taken&1)) && fire(b)==(is_b && !(taken&2)),
            "service selection");
      if (fire(a)) taken|=1;
      if (fire(b)) taken|=2;
      check(fire(out)==(rotate && e==3), "workload acceptance");
      if (fire(out)) {
        check(out.dat.read()==42 && taken==3, "premature or incorrect result");
        acceptance=e;
      }
      wait(100,SC_PS);
      check(u.got_a.read()==bool(taken&1) && u.got_b.read()==bool(taken&2), "retirements");
      check(cover.read()==unsigned(e==1 ? open_prefix : rotate ? met : missed),
            "bounded service classification");
      wait();
    }
    check(always==(rotate ? 0u : start_b ? 2u : 1u), "constant-mode eligibility");
    check(received==(rotate ? 42u : 0u) && acceptance==(rotate ? 3u : 0u), "result history");
    std::cout << name() << "   constant clauses=" << always << " first two=" << seen
              << " acceptance=" << acceptance << "\n";
    checked=true;
  }

  void trace(sc_trace_file *tf) {
    const std::string p=std::string(name())+".";
    trace_bus(tf,a,p+"a"); trace_bus(tf,b,p+"b"); trace_bus(tf,out,p+"out");
    sc_trace(tf,mode_b,p+"mode_b"); sc_trace(tf,possible,p+"possible"); sc_trace(tf,cover,p+"cover");
    sc_trace(tf,u.got_a,p+"got_a"); sc_trace(tf,u.got_b,p+"got_b");
  }
};

int sc_main(int argc,char **argv) {
  simulation sim(argc,argv);
  Top aa("aa",false,false), bb("bb",true,false), ab("ab",false,true), ba("ba",true,true);
  sim.bind(aa); sim.bind(bb); sim.bind(ab); sim.bind(ba);
  sim.start(); sc_start(13,SC_NS);
  // Exhaust the Boolean domain at the very first required sample. No
  // suffix can repair a violation of an always-clause on that edge.
  unsigned only_a=0, only_b=0, both=0;
  for (bool b:{false,true}) {
    const bool A=!b, B=b;
    only_a+=A; only_b+=B; both+=A && B;
  }
  check(only_a==1 && only_b==1 && both==0, "first-sample truth table");
  check(aa.possible.read()==1 && bb.possible.read()==2 &&
        ab.cover.read()==met && ba.cover.read()==met, "individual and compatible witnesses");
  std::cout << "joint constant choices=" << both << " bounded witnesses=2\n";
  return sim.result(aa.checked && bb.checked && ab.checked && ba.checked);
}
