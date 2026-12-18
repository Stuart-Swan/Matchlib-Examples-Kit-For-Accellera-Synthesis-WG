#include "dut.h"
#include "../rules_common/sim.h"

struct lane : sc_module {
  msg_channel<word_t> SC_NAMED(a), SC_NAMED(b);
  msg_channel<pair_t> SC_NAMED(out);
  sc_signal<bool> SC_NAMED(gate);
  join_net u;

  lane(sc_module_name name,network n) : sc_module(name),u("u",n) {
    u.a(a); u.b(b); u.out(out); u.gate(gate);
#ifndef __SYNTHESIS__
    a.disable_spawn_out(); b.disable_spawn_out(); out.disable_spawn_in();
#endif
  }

  void drive(unsigned mask,bool g) {
    a.vld=bool(mask&1); b.vld=bool(mask&2); out.rdy=bool(mask&4); gate=g;
    a.dat=0x10+mask; b.dat=0x80+mask;
  }

  unsigned signals() const {
    return unsigned(a.rdy.read())+2*unsigned(b.rdy.read())+4*unsigned(out.vld.read());
  }

  void trace(sc_trace_file *tf,const std::string& p) {
    trace_bus(tf,a,p+"a"); trace_bus(tf,b,p+"b"); trace_bus(tf,out,p+"out");
    sc_trace(tf,gate,p+"gate");
  }
};

struct Top : sc_module {
  sc_in<bool> SC_NAMED(clk), SC_NAMED(rst_bar);
  lane ref{"ref",direct}, good{"good",factored}, idle{"idle",self_gated}, stale{"stale",factored};
  sc_signal<unsigned> SC_NAMED(roots);
  sc_signal<bool> SC_NAMED(idle_error), SC_NAMED(root_error);
  bool checked=false;

  SC_CTOR(Top) {
    SC_THREAD(run); sensitive << clk.pos(); reset_signal_is(rst_bar,false);
  }

  void drive(unsigned m) {
    roots=m;
    const bool g=bool(m&8);
    ref.drive(m,g); good.drive(m,g); idle.drive(m,g);
    stale.drive(m,g && m!=15);              // Different gate root on the last trial.
  }

  void run() {
    drive(0); idle_error=false; root_error=false;
    wait();
    unsigned idle_count=0, gate_count=0, ignores=0, transfers=0;
    for (unsigned m=0;m<16;++m) {
      drive(m);
      wait();                               // Sample after all combinational updates.
      const unsigned expected=(m==14 || m==15 ? 1u : 0u) |
                              (m==13 || m==15 ? 2u : 0u) |
                              (m==11 || m==15 ? 4u : 0u);
      check(ref.signals()==expected && good.signals()==expected,"settled signature");
      const bool idle_bad=ref.signals()!=idle.signals();
      const bool root_bad=ref.gate.read()!=stale.gate.read();
      idle_error=idle_bad; root_error=root_bad;
      check(idle_bad==(m==14) && idle.signals()==(m==14 ? 0u : expected),"idle availability");
      check(root_bad==(m==15) && stale.signals()==(root_bad ? 0u : expected),"gate mismatch");
      idle_count+=idle_bad; gate_count+=root_bad;
      for (const lane *x:{&ref,&good,&idle,&stale}) {
        check(fire(x->a)==fire(x->b) && fire(x->b)==fire(x->out),"split join");
        check(fire(x->out)==(m==15 && x!=&stale),"transfer check");
        if (x->out.vld.read())
          check(x->out.dat.read()==(0x1080+257*m),"valid payload, including stalled offer");
      }
      if (!ref.out.vld.read() && ref.out.dat.read()!=good.out.dat.read()) ++ignores;
      if (fire(ref.out)) ++transfers;
    }
    drive(0);
    check(idle_count==1 && gate_count==1 && ignores==14 && transfers==1,"coverage counts");
    std::cout << "16 masks, idle mismatch=14 gate mismatch=15 ignored invalid words="
              << ignores << " joined transfers=" << transfers << "\n";
    checked=true;
  }

  void trace(sc_trace_file *tf) {
    ref.trace(tf,"ref."); good.trace(tf,"good."); idle.trace(tf,"idle."); stale.trace(tf,"stale.");
    sc_trace(tf,roots,"roots"); sc_trace(tf,idle_error,"idle_error"); sc_trace(tf,root_error,"root_error");
  }
};

int sc_main(int argc,char **argv) {
  simulation sim(argc,argv);
  Top top("top"); sim.bind(top); sim.start(); sc_start(20,SC_NS);
  return sim.result(top.checked);
}
