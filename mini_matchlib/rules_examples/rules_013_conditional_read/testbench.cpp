#include "dut.h"
#include "../rules_common/sim.h"

// Run each continuation twice on independent, identically driven ports.
// All share one fixed configuration. The observer does not feed the DUT.
struct Top : sc_module {
  sc_in<bool> SC_NAMED(clk);
  sc_in<bool> SC_NAMED(rst_bar);
  sc_signal<word_t> SC_NAMED(cfg);
  msg_channel<word_t> SC_NAMED(bit_in);
  msg_channel<word_t> SC_NAMED(result);
  dut proc;
  sc_signal<int> SC_NAMED(choice);  // Driven by the environment after a.
  int binding = -1, transfer = -1, reads = 0;
  bool checked = false;
  sc_signal<int> SC_NAMED(record);

  SC_HAS_PROCESS(Top);
  Top(sc_module_name name, bool reduced)
      : sc_module(name), proc("proc",reduced) {
    cfg = 7;
    choice = -1;
    proc.clk(clk); proc.rst_bar(rst_bar); proc.cfg(cfg);
    proc.bit_in(bit_in); proc.out1(result);
    SC_THREAD(producer);
    sensitive << clk.pos();
    reset_signal_is(rst_bar, false);
    SC_THREAD(consumer);
    sensitive << clk.pos();
    reset_signal_is(rst_bar, false);
    SC_THREAD(monitor);
    sensitive << clk.pos();
    reset_signal_is(rst_bar, false);
  }

  void producer() {
    bit_in.reset_push();
    wait();
    wait(3);
    if (choice.read()>=0) bit_in.push(word_t(choice.read()));
  }

  void consumer() {
    result.reset_pop();
    wait();
    const word_t y = result.pop();
    check(choice.read()>=0 && y==(choice.read() ? 7 : 0), "consumer returned wrong value");
  }

  void monitor() {
    record = -1;
    wait();
    wait();
    for (int t=1; t<=8; ++t) {
      const int bit = choice.read();
      if (t==1) {
        binding = cfg.read().to_uint();
        record = binding;   // CO1 observation, independent of the future bit.
        check(bit==-1 && !bit_in.vld && !proc.read_count.read(), "input known before branch");
      }
      check(cfg.read().to_int()==binding && binding==7, "unstable configuration");
      check(fire(bit_in)==(bit>=0 && t==4), "wrong bit transfer");
      if (fire(bit_in)) check(bit_in.dat.read().to_int()==bit, "wrong bit value");
      check(fire(result)==(bit>=0 && t==5), "missing or extra result");
      if (fire(result)) {
        transfer = result.dat.read().to_uint();
        check(transfer==(bit ? binding : 0), "branch value");
      }
      if (t<=4 || bit<0) check(!result.vld, "premature Push");
      wait(100,SC_PS);
      check(record.read()==7, "lost initial configuration record");
      check(proc.popped.read()==(bit>=0 && t>=4), "wrong Pop return");
      reads = proc.read_count.read();
      check(reads==int(!proc.substitute && bit==1 && t>=4), "wrong cfg evaluation count");
#ifdef __SYNTHESIS__
      const int returned = 5;
#else
      const int returned = 4;
#endif
      check(proc.done.read()==(bit>=0 && t>=returned), "unexpected completion");
      wait();
    }
    std::cout << name() << "   cfg at a=" << binding << "   expression reads=" << reads
              << "   result=" << (transfer<0 ? "pending" : std::to_string(transfer)) << "\n";
    checked = true;
  }

  void trace(sc_trace_file *tf) {
    const std::string p = std::string(name())+".";
    trace_bus(tf,bit_in,p+"bit"); trace_bus(tf,result,p+"result");
    sc_trace(tf,choice,p+"choice"); sc_trace(tf,cfg,p+"cfg"); sc_trace(tf,record,p+"record");
    sc_trace(tf,proc.popped,p+"popped"); sc_trace(tf,proc.read_count,p+"reads");
    sc_trace(tf,proc.done,p+"done");
  }
};

int sc_main(int argc, char **argv) {
  simulation sim(argc,argv);
  Top yes("yes",false), no("no",false), pending("pending",false);
  Top yes7("yes7",true), no7("no7",true), pending7("pending7",true);
  Top *original[] = {&yes,&no,&pending};
  Top *reduced[] = {&yes7,&no7,&pending7};
  for (int i=0; i<3; ++i) { sim.bind(*original[i]); sim.bind(*reduced[i]); }
  sim.start();
  sc_start(2,SC_NS);  // 7.5 ns. The common anchor at 7 ns is past.
  yes.choice = 1; yes7.choice = 1;
  no.choice = 0; no7.choice = 0;
  sc_start(9,SC_NS);
  bool complete = true;
  for (int i=0; i<3; ++i) {
    complete = complete && original[i]->checked && reduced[i]->checked;
    check(original[i]->binding==reduced[i]->binding &&
          original[i]->transfer==reduced[i]->transfer, "substitution changed observation");
  }
  // A completed true path refutes absence. A completed false path refutes
  // presence. A pending path by itself would not refute either alternative.
  const bool refute_absence = yes.proc.done && yes.reads>0;
  const bool refute_presence = no.proc.done && no.reads==0;
  check(refute_absence && refute_presence && yes.binding==no.binding &&
        no.binding==pending.binding, "conditional Read counterexample missing");
  if (refute_absence && refute_presence)
    std::cout << "Anchor a has a binding only. Both fixed Read decisions fail (expected).\n";
  return sim.result(complete);
}
