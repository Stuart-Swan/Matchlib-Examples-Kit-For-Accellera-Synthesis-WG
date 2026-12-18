#include "dut.h"
#include "../rules_common/sim.h"
#include <array>
#include <vector>

struct Top : sc_module {
  sc_in<bool> SC_NAMED(clk), SC_NAMED(rst_bar);
  msg_channel<word_t> SC_NAMED(c);
  dut pipe;
  const bool supply;
  const bool expect_reach, expect_stall;
  bool checked=false;

  SC_HAS_PROCESS(Top);
  Top(sc_module_name name,behavior m,bool data,bool reach_fault=false,bool stall_fault=false)
    : sc_module(name),pipe("pipe",m),supply(data),
      expect_reach(reach_fault),expect_stall(stall_fault) {
    pipe.clk(clk); pipe.rst_bar(rst_bar); pipe.input(c);
#ifndef __SYNTHESIS__
    c.disable_spawn_out();
#endif
    SC_THREAD(peer);
    sensitive << clk.pos();
    reset_signal_is(rst_bar,false);
    SC_THREAD(monitor);
    sensitive << clk.pos();
    reset_signal_is(rst_bar,false);
  }

  void peer() {
    c.vld=false; c.dat=41;
    wait();
    if (!supply) return;           // Permanently absent, no timer
    wait(4);
    c.vld=true;
    do { wait(); } while (!c.rdy);
    c.vld=false;
  }

  using state=std::array<unsigned,14>;
  state snapshot() {
    return {{pipe.s[0].read(),pipe.s[1].read(),pipe.s[2].read(),
             pipe.done.read(),pipe.block.read(),pipe.reached.read(),
             pipe.saved.read().to_uint(),pipe.departed.read(),c.vld.read(),c.dat.read().to_uint(),
             pipe.started.read(),pipe.data[0].read().to_uint(),pipe.data[1].read().to_uint(),
             pipe.data[2].read().to_uint()}};
  }

  void monitor() {
    wait(); wait();
    const bool up=pipe.upstream_wait;
    const bool squeezed=pipe.mode==compress || pipe.mode==new_reach;
    std::vector<unsigned> exits;
    bool bad_reach=false, bad_drain=false;
    int y_move=0;
    for (int t=1; t<=11; ++t) {
      const state before=snapshot();
      check(c.rdy.read()==(up || (t>=2 && (!supply || t<=5))),"request persistence");
      check(fire(c)==(supply && t==5),"input clock");
      wait(100,SC_PS);
      const state after=snapshot();
      for (unsigned i=0;i<3;++i)
        if (after[i]) check(after[11+i]==(after[i]==1 ? 12u : 23u),"operand changed owner");
      if (!up && t==1) check(after[0]==2 && after[1]==0 && after[2]==1,"old empty test");
      if (before[0]==2 && after[1]==2) y_move=t;
      if (!up && t>=2 && t<=5) {
        const bool moved=squeezed && t>=3;
        check(after[0]==(moved ? 0u : 2u) && after[1]==(moved ? 2u : 0u) && after[2]==1,
              "wrong placement behind X");
      }
      if (before[4] && !before[5] && after[5]) bad_reach=true;
      check(after[6]==((supply && t>=5) ? 41u : 0u),"lost input payload");
      if (after[7]) exits.push_back(after[7]);
      // An exit pulse on edge 8 clears on 9. Include that register in
      // the fixed point comparison beginning with the next full edge.
      unsigned out=0;
      if (up && t==1 && pipe.mode==upstream) out=1;
      if (supply && t==6 && pipe.mode!=freeze_x) out=1;
      if (supply && t==8 && !expect_stall) out=2;
      check(after[7]==out,"wrong exit edge or identity");
      if (t>=10) {
        // The peer is now quiescent forever. The clocked controller has
        // no hidden counter. One fixed point repeats with the same input.
        check(before==after,"tail is not stationary");
        bool clear=true;
        for (int i=2; i>=0; --i) {
          if (!after[i]) continue;
          const bool incomplete=!after[3] && (up ? i==0 : i==2);
          if (incomplete) clear=false;
          else if (clear) bad_drain=true;
        }
      }
      wait();
    }
    check(bad_reach==expect_reach && bad_drain==expect_stall,"wrong conformance verdict");
    if (!up) check(y_move==(squeezed ? 3 : (supply && pipe.mode!=freeze_y ? 6 : 0)),
                   "wrong first move of Y");
    if (supply && !expect_stall) check(exits==std::vector<unsigned>{1,2},"drain order");
    if (up && !expect_stall) check(exits==std::vector<unsigned>{1},"upstream blocked exit");
    if (!supply && !up) check(exits.empty(),"fabricated exit without X input");
    std::cout << name() << "  first Y move=" << y_move << "  exits=" << exits.size()
              << "  prohibited reach=" << bad_reach << "  stuck complete work=" << bad_drain << "\n";
    checked=true;
  }

  void trace(sc_trace_file *tf) {
    const std::string p=std::string(name())+".";
    trace_bus(tf,c,p+"input");
    for (int i=0; i<3; ++i) sc_trace(tf,pipe.s[i],p+"s"+std::to_string(i));
    for (int i=0; i<3; ++i) sc_trace(tf,pipe.data[i],p+"data"+std::to_string(i));
    sc_trace(tf,pipe.done,p+"done"); sc_trace(tf,pipe.block,p+"block");
    sc_trace(tf,pipe.saved,p+"saved"); sc_trace(tf,pipe.reached,p+"reached");
    sc_trace(tf,pipe.departed,p+"exit");
  }
};

int sc_main(int argc,char **argv) {
  simulation sim(argc,argv);
  Top a("wait_open",wait_for_x,false), b("compressed",compress,false);
  Top c("illegal",new_reach,false,true), d("restart",wait_for_x,true);
  Top e("compressed_restart",compress,true), f("stuck_x",freeze_x,true,false,true);
  Top g("stuck_y",freeze_y,true,false,true), h("upstream_wait",upstream,false);
  Top j("global_stall",global_stop,false,false,true);
  Top *all[]={&a,&b,&c,&d,&e,&f,&g,&h,&j};
  for (auto x:all) sim.bind(*x);
  sim.start(); sc_start(15,SC_NS);
  bool done=true;
  for (auto x:all) done &= x->checked;
  return sim.result(done);
}
