#include "dut.h"
#include "../rules_common/sim.h"

struct Top : sc_module {
  sc_in<bool> SC_NAMED(clk), SC_NAMED(rst_bar);
  sc_signal<word_t> SC_NAMED(z);
  sc_signal<int> SC_NAMED(choice);
  msg_channel<word_t> SC_NAMED(bit), SC_NAMED(out);
  dut u;
  unsigned binding = 0, answer = 0;
  bool checked = false;

  SC_HAS_PROCESS(Top);
  Top(sc_module_name name,program p) : sc_module(name),u("u",p) {
    z = 7; choice = -1;
    u.clk(clk); u.rst_bar(rst_bar); u.z(z); u.bit_in(bit); u.result(out);
    SC_THREAD(stim); sensitive << clk.pos(); reset_signal_is(rst_bar,false);
    SC_THREAD(resp); sensitive << clk.pos(); reset_signal_is(rst_bar,false);
    SC_THREAD(monitor); sensitive << clk.pos(); reset_signal_is(rst_bar,false);
  }

  void stim() {
    bit.reset_push(); wait(); wait(3);
    bit.push(choice.read());
  }

  void resp() {
    out.reset_pop(); wait(); answer = out.pop().to_uint();
  }

  void monitor() {
    wait(); wait();
    for (unsigned e=1; e<=7; ++e) {
      if (e==1) {
        binding = z.read().to_uint();
        check(choice.read()==-1 && !bit.vld.read(), "branch known at anchor");
      }
      check(binding==7 && z.read()==binding, "changed binding");
      check(fire(bit)==(e==4) && fire(out)==(e==5), "transfer schedule");
      if (fire(bit)) check(bit.dat.read().to_int()==choice.read(), "wrong continuation");
      if (fire(out)) check(out.dat.read()==14, "unexpected output");
      const bool twice = u.mode==unconditional || (u.mode==conditional && choice.read()==1);
      wait(100,SC_PS);
      const bool active = twice && e>=4;
      check(u.uses.read()==(active ? 2u : 0u), "expression count");
      check(u.site1.read()==(active ? 0x107u : 0u), "first evaluation or binding");
      check(u.site2.read()==(active ? 0x207u : 0u), "second evaluation or binding");
      wait();
    }
    check(u.done.read() && answer==14, "normal completion");
    checked = true;
  }

  void trace(sc_trace_file *tf) {
    const std::string p=std::string(name())+".";
    trace_bus(tf,bit,p+"bit"); trace_bus(tf,out,p+"out");
    sc_trace(tf,z,p+"z"); sc_trace(tf,u.site1,p+"site1"); sc_trace(tf,u.site2,p+"site2");
    sc_trace(tf,u.uses,p+"uses"); sc_trace(tf,u.done,p+"done");
  }
};

// Exactly the two bit choices are admitted here, and both must finish.
// 0 = absence, 1 = one logical Read, 2 = neither decision justified.
unsigned classify(const Top& zero,const Top& one) {
  check(zero.checked && one.checked && zero.binding==one.binding, "continuation domain");
  const unsigned x = zero.u.uses.read(), y = one.u.uses.read();
  const unsigned decision = x && y ? 1 : x || y ? 2 : 0;
  std::cout << zero.name() << " / " << one.name() << "   uses=" << x << "," << y
            << "   " << (decision==2 ? "binding only" : decision ? "one Read" : "absent") << "\n";
  return decision;
}

int sc_main(int argc,char **argv) {
  simulation sim(argc,argv);
  Top c0("skip",conditional), c1("twice",conditional);
  Top a0("always0",unconditional), a1("always1",unconditional);
  Top n0("never0",constant_only), n1("never1",constant_only);
  Top* all[] = {&c0,&c1,&a0,&a1,&n0,&n1};
  for (auto t : all) sim.bind(*t);
  sim.start(); sc_start(2,SC_NS);               // Past the 7 ns anchor
  for (unsigned i=0; i<6; ++i) all[i]->choice = i%2;
  sc_start(10,SC_NS);
  check(classify(c0,c1)==2, "conditional process Read must be rejected");
  check(classify(a0,a1)==1, "repeated evaluations share a logical Read");
  check(classify(n0,n1)==0, "absence must be determined at the anchor");
  bool complete = true;
  for (auto t : all) complete &= t->checked;
  return sim.result(complete);
}
