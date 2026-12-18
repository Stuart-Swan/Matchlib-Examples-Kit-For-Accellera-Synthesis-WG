#include "dut.h"
#include "../rules_common/sim.h"

enum scenario { empty_loop, no_input, bypass, normal, changed };

struct Top : sc_module {
  sc_in<bool> SC_NAMED(clk), SC_NAMED(rst_bar);
  sc_signal<word_t> SC_NAMED(n), SC_NAMED(m);
  sync_channel<> SC_NAMED(cfg);
  msg_channel<word_t> SC_NAMED(input), SC_NAMED(output);
  dut SC_NAMED(p);
  const scenario trial;
  bool checked=false;

  SC_HAS_PROCESS(Top);
  Top(sc_module_name name,scenario s) : sc_module(name), trial(s) {
    p.clk(clk); p.rst_bar(rst_bar); p.g(cfg); p.count(n); p.mask(m);
    p.in1(input); p.out1(output);
#ifndef __SYNTHESIS__
    output.disable_spawn_in();
#endif
    SC_THREAD(controller);
    sensitive << clk.pos();
    reset_signal_is(rst_bar,false);
    SC_THREAD(producer);
    sensitive << clk.pos();
    reset_signal_is(rst_bar,false);
    SC_THREAD(monitor);
    sensitive << clk.pos();
    reset_signal_is(rst_bar,false);
  }

  void controller() {
    cfg.reset_push(); n=0; m=0;
    wait();
    wait();
    while (!cfg.rdy) wait();
    n=trial==empty_loop ? 0 : (trial==normal || trial==changed ? 2 : 1);
    m=0xf0;
    cfg.sync_write();
    if (trial==changed) {
      wait();
      m=0x0f;                 // No new transaction. Deliberate CVG2 failure.
      wait(2);
      m=0xf0;
    }
  }

  void producer() {
    input.reset_push();
    wait();
    if (trial==no_input || trial==empty_loop) return;
    wait(4);
    input.push(trial==bypass ? 0 : 0xd6);
    if (trial!=bypass) {
      // The serial Push returns one edge later. Use the same second
      // physical launch window in both builds.
#ifdef __SYNTHESIS__
      wait(2);
#else
      wait(3);
#endif
      input.push(0x6b);
    }
  }

  void monitor() {
    output.rdy=false;
    wait();
    output.rdy=true;
    wait();
    unsigned records=0, bound_n=0, bound_m=0, delivered=0, use_count=0;
    const bool two=trial==normal || trial==changed;
    const unsigned length=trial==empty_loop ? 0u : (two ? 2u : 1u);
    const bool data=two || trial==bypass;
    int changed_at=0, wrong_use=0, wrong_output=0;
    for (int t=1; t<=11; ++t) {
      check(cfg.rdy.read()==(t<=2) && cfg.vld.read()==(t==2),"configuration handshake");
      if (cfg.rdy && cfg.vld) {
        ++records;             // Attach both fields at the actual paired commit.
        bound_n=n.read().to_uint(); bound_m=m.read().to_uint();
        check(bound_n==length && bound_m==0xf0,"incomplete configuration");
      }
      if (records && !changed_at && (n.read()!=bound_n || m.read()!=bound_m))
        changed_at=t;
      check(fire(input)==((data && t==5) || (two && t==8)),"input transfer");
      if (fire(input)) check(input.dat.read()==(trial==bypass ? 0 : t==5 ? 0xd6 : 0x6b),
                             "input payload");
      if (trial==no_input && t>2) check(input.rdy && !input.vld,"Pop did not remain open");
      check(fire(output)==((data && t==6) || (two && t==9)),"output transfer");
      if (fire(output)) {
        const unsigned x=trial==bypass ? 0u : (delivered==0 ? 0xd6u : 0x6bu);
        if (output.dat.read()!=(x & bound_m) && !wrong_output) wrong_output=t;
        const unsigned expected=trial==changed && t==6 ? 0x06u : (x & 0xf0u);
        check(output.dat.read()==expected,"wrong masked word");
        ++delivered;
      }
      wait(100,SC_PS);
      check(records==unsigned(t>=2),"missing or duplicated Config");
      if (p.masks.read()!=use_count) {
        ++use_count;
        if (!wrong_use && p.last_mask.read()!=bound_m) wrong_use=t;
      }
      check(p.masks.read()==(two ? unsigned(t>=5)+unsigned(t>=8) : 0u),"mask use");
#ifdef __SYNTHESIS__
      const int first=6, second=9;
#else
      const int first=5, second=8;
#endif
      const unsigned tests=unsigned(t>=2)+unsigned(data && t>=first)+unsigned(two && t>=second);
      check(p.bounds.read()==tests,"loop condition count");
      check(p.done.read()==(t>=2 && tests>length),"loop completion");
      wait();
    }
    check(changed_at==(trial==changed ? 4 : 0) && wrong_use==(trial==changed ? 5 : 0)
          && wrong_output==(trial==changed ? 6 : 0),"configuration isolation verdict");
    std::cout << name() << "  Config=(" << bound_n << "," << bound_m << ") x" << records
              << "  bound tests=" << p.bounds << "  mask uses=" << use_count
              << "  outputs=" << delivered << "  done=" << p.done;
    if (changed_at) std::cout << "  expected mismatch: pin/use/output at "
                              << changed_at << "/" << wrong_use << "/" << wrong_output;
    std::cout << "\n";
    checked=true;
  }

  void trace(sc_trace_file *tf) {
    const std::string k=std::string(name())+".";
    trace_bus(tf,input,k+"input"); trace_bus(tf,output,k+"output");
    sc_trace(tf,cfg.rdy,k+"ready"); sc_trace(tf,cfg.vld,k+"valid");
    sc_trace(tf,n,k+"count"); sc_trace(tf,m,k+"mask");
    sc_trace(tf,p.bounds,k+"bounds"); sc_trace(tf,p.masks,k+"masks");
    sc_trace(tf,p.last_mask,k+"last_mask"); sc_trace(tf,p.done,k+"done");
  }
};

int sc_main(int argc,char **argv) {
  simulation sim(argc,argv);
  Top z("zero",empty_loop), b("blocked",no_input), x("skip",bypass);
  Top a("data",normal), c("unstable",changed);
  sim.bind(z); sim.bind(b); sim.bind(x); sim.bind(a); sim.bind(c);
  sim.start(); sc_start(15,SC_NS);
  return sim.result(z.checked && b.checked && x.checked && a.checked && c.checked);
}
