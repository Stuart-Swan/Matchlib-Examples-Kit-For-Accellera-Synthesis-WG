#include "dut.h"
#include "../rules_common/sim.h"
#include <array>

struct Top : sc_module {
  sc_in<bool> SC_NAMED(clk), SC_NAMED(rst_bar);
  msg_channel<word_t> SC_NAMED(c);
  sc_signal<bool> SC_NAMED(permission);
  dut pipe;
  const int allow_at, entry_at;
  const bool expect_illegal, expect_refusal;
  bool checked=false;

  SC_HAS_PROCESS(Top);
  Top(sc_module_name name,bool input,policy p,int allow,int expected,
      bool illegal=false,bool stuck=false)
    : sc_module(name),pipe("pipe",input,p),allow_at(allow),entry_at(expected),
      expect_illegal(illegal),expect_refusal(stuck) {
    pipe.clk(clk); pipe.rst_bar(rst_bar); pipe.in1(c); pipe.permitted(permission);
#ifndef __SYNTHESIS__
    c.disable_spawn_out();
#endif
    SC_THREAD(control);
    sensitive << clk.pos();
    reset_signal_is(rst_bar,false);
    SC_THREAD(data);
    sensitive << clk.pos();
    reset_signal_is(rst_bar,false);
    SC_THREAD(monitor);
    sensitive << clk.pos();
    reset_signal_is(rst_bar,false);
  }

  void control() {
    permission=false;
    wait();
    if (!allow_at) return;
    if (allow_at>1) wait(allow_at-1);
    permission=true;
  }
  void data() {
    c.vld=false; c.dat=53;
    wait();
    if (!pipe.needs_pop) return;
    wait(4);
    c.vld=true;
    do { wait(); } while (!c.rdy);
    c.vld=false;
  }

  using state=std::array<unsigned,9>;
  state snapshot() {
    return {{pipe.front.read(),pipe.last.read(),pipe.exit_id.read(),pipe.blocked.read(),
             pipe.entered.read(),pipe.got.read(),permission.read(),c.vld.read(),c.dat.read().to_uint()}};
  }

  void monitor() {
    wait(); wait();
    int entered=0, windows=0;
    unsigned exits=0;
    bool illegal=false, refused=false, prev=false;
    const bool pop=pipe.needs_pop;
    for (int t=1; t<=13; ++t) {
      const state old=snapshot();
      const bool need=pop && t>=3 && t<=5;
      const bool forbidden=pop && (t==4 || t==5);
      check(c.rdy.read()==need && fire(c)==(pop && t==5),"Pop clock or persistence");
      check(pipe.blocked.read()==forbidden,"wrong inherited restriction");
      check(permission.read()==(allow_at && t>=allow_at),"control permission");
      const bool eligible=!entered && permission && !forbidden && !need;
      if (eligible && !prev) ++windows;
      prev=eligible;
      wait(100,SC_PS);
      const state now=snapshot();
      if (now[4] && !old[4]) {
        check(!entered && !old[0] && now[0]==3,"entry ownership");
        entered=t;
        if (!old[6] || forbidden) illegal=true;
      }
      if (now[2]) {
        ++exits;
        check(now[2]==exits,"iteration skip, duplication or overtaking");
      }
      check(pipe.got.read()==(pop && t>=5),"old Pop lost");
      if (t>=12) {
        // Both driver threads have terminated. These registers, constants
        // and input pins determine the next transition on every clock.
        check(old==now,"tail has not reached a fixed point");
        if (eligible && !now[4]) refused=true;
      }
      wait();
    }
    check(entered==entry_at && illegal==expect_illegal && refused==expect_refusal,
          "entry timing or verdict");
    const int expected_windows=!allow_at ? 0 : (pop && !expect_illegal ? 2 : 1);
    check(windows==expected_windows,"did not reapply eligibility after interruption");
    check(exits==(entry_at ? 3u : 2u),"residual work did not drain");
    std::cout << name() << "  eligible intervals=" << windows << "  entry=" << entered
              << " (0 absent)  illegal=" << illegal << "  refusal=" << refused << "\n";
    checked=true;
  }

  void trace(sc_trace_file *tf) {
    const std::string p=std::string(name())+".";
    trace_bus(tf,c,p+"input");
    sc_trace(tf,permission,p+"permitted"); sc_trace(tf,pipe.front,p+"front");
    sc_trace(tf,pipe.last,p+"last"); sc_trace(tf,pipe.exit_id,p+"exit");
    sc_trace(tf,pipe.blocked,p+"blocked"); sc_trace(tf,pipe.entered,p+"entered");
    sc_trace(tf,pipe.got,p+"got");
  }
};

int sc_main(int argc,char **argv) {
  simulation sim(argc,argv);
  Top a("residual",false,normal,1,3), b("late_control",false,normal,5,5);
  Top c("no_permission",false,normal,0,0), d("refusal",false,refuse,1,0,false,true);
  Top e("interrupted",true,normal,1,6), f("early",true,past_block,1,4,true);
  Top g("release",true,on_release,1,5,true), h("lost_restart",true,refuse,1,0,false,true);
  Top *all[]={&a,&b,&c,&d,&e,&f,&g,&h};
  for (auto x:all) sim.bind(*x);
  sim.start(); sc_start(17,SC_NS);
  bool done=true;
  for (auto x:all) done &= x->checked;
  return sim.result(done);
}
