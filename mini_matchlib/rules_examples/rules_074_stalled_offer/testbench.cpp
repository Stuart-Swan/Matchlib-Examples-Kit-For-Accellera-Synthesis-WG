#include "dut.h"
#include "../rules_common/sim.h"

struct Top : sc_module {
  sc_in<bool> SC_NAMED(clk), SC_NAMED(rst_bar);
  sc_signal<bool> SC_NAMED(local_bar), SC_NAMED(disturb);
  sc_signal<unsigned> SC_NAMED(epoch), SC_NAMED(diagnosis), SC_NAMED(first_fault);
  msg_channel<word_t> SC_NAMED(link);
  dut u;
  const bool reset_case;
  unsigned bad = 0, key = 0, commits = 0;
  unsigned samples[9] = {};
  bool checked = false;

  SC_HAS_PROCESS(Top);
  Top(sc_module_name name,behavior b,bool reset=false)
    : sc_module(name),u("u",b),reset_case(reset) {
    u.clk(clk); u.rst_bar(local_bar); u.tx(link); u.disturb(disturb); u.epoch(epoch);
#ifndef __SYNTHESIS__
    link.disable_spawn_in();
#endif
    SC_THREAD(control); sensitive << clk.pos(); reset_signal_is(rst_bar,false);
    SC_THREAD(peer); sensitive << clk.pos(); reset_signal_is(local_bar,false);
    SC_THREAD(monitor); sensitive << clk.pos(); reset_signal_is(rst_bar,false);
  }

  void control() {
    local_bar = false; epoch = 1; disturb = false;
    wait();
    for (unsigned e=1; e<=10; ++e) {
      local_bar = !(reset_case && e==4);
      epoch = reset_case && e>4 ? 2 : 1;
      disturb = e==5;
      wait();
    }
  }

  void peer() {
    link.rdy = false; wait();
    // Make the same one-edge offer on edge 7 in either epoch.
    if (epoch.read()==1) wait(5); else wait();
    link.rdy = true; wait();
    link.rdy = false;
    while (true) wait();
  }

  void monitor() {
    first_fault = 0; diagnosis = 0;
    wait(); wait();
    unsigned pending = 0, byte = 0, code = 0, cancelled = 0;
    for (unsigned e=1; e<=9; ++e) {
      const bool v = link.vld.read(), reset = !local_bar.read();
      const unsigned x = link.dat.read().to_uint(), id = u.owner.read();
      samples[e-1] = (unsigned(v)<<9) | (unsigned(link.rdy.read())<<8) | x;
      check(reset==(reset_case && e==4), "wrong reset sample");
      check(fire(link)==(e==7), "wrong commit edge");
      if (e==6) check(v && x==42 && id==(reset_case ? 2u : 1u), "restored descriptor");
      if (e==2 || (reset_case && e==6))
        check(v && id==(e==2 ? 1u : 2u) && x==42, "initial Issue identity");
      if (reset) {
        check(pending && v && !link.rdy.read(), "expected pending request at reset");
        pending = 0; ++cancelled;
      } else {
        if (pending && !bad) {
          code = !v ? 1 : x!=byte ? 2 : id!=pending ? 3 : 0;
          if (code) bad = e;
        }
        if (!pending && v) {
          check(e==2 || (reset_case && e==6), "spurious request");
          pending = id; byte = x;
        }
        if (fire(link)) {
          check(pending==id && x==42, "wrong owner or word on commitment");
          key = id; ++commits; pending = 0;
        }
      }
      first_fault = bad; diagnosis = code;
      wait(100,SC_PS);
      check(u.done.read()==(e>=7), "completion state");
      // The next Issue can be driven just after edge 1 or restart edge 5.
      const bool launching = e==1 || (reset_case && e==5);
      check(u.live.read()==(launching || pending), "owner lifetime");
      wait();
    }
    const unsigned expected = u.mode==withdraw ? 1 : u.mode==change_byte ? 2 :
                              u.mode==change_owner ? 3 : 0;
    check(code==expected && bad==(expected ? 5u : 0u), "first persistence fault");
    check(commits==1 && cancelled==unsigned(reset_case) && key==1+cancelled, "epoch ledger");
    std::cout << name() << "   cancel=" << cancelled << " commit owner=" << key
              << " first fault=" << bad << " diagnosis=" << code << "\n";
    checked = true;
  }

  void trace(sc_trace_file *tf) {
    const std::string p=std::string(name())+".";
    trace_bus(tf,link,p+"link"); sc_trace(tf,local_bar,p+"local_bar");
    sc_trace(tf,u.live,p+"live"); sc_trace(tf,u.done,p+"done");
    sc_trace(tf,u.owner,p+"owner"); sc_trace(tf,first_fault,p+"fault");
    sc_trace(tf,diagnosis,p+"diagnosis");
  }
};

int sc_main(int argc,char **argv) {
  simulation sim(argc,argv);
  Top a("stable",hold), b("drop",withdraw), c("byte",change_byte);
  Top d("tag",change_owner), f("reset",hold,true);
  sim.bind(a); sim.bind(b); sim.bind(c); sim.bind(d); sim.bind(f);
  sim.start(); sc_start(15,SC_NS);
  for (unsigned k=0; k<9; ++k) {
    check(b.samples[k]==f.samples[k], "drop and reset must share link samples");
    check(a.samples[k]==d.samples[k], "tag change must preserve link samples");
  }
  return sim.result(a.checked && b.checked && c.checked && d.checked && f.checked);
}
