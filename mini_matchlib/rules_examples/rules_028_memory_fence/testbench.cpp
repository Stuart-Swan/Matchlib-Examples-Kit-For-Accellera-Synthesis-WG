#include "dut.h"
#include "../rules_common/memory_audit.h"

using audit = fence_audit;
struct prediction {
  const char *ops;              // one character per edge, including idle edges
  int sync_edge;
  bool prior_store;
  audit::verdict why;
  int reject_edge;
  unsigned ram, result;
};

struct Top : sc_module {
  sc_in<bool> SC_NAMED(clk), SC_NAMED(rst_bar);
  dut model;
  const prediction want;
  bool checked=false;

  SC_HAS_PROCESS(Top);
  Top(sc_module_name name, schedule plan, prediction expected)
    : sc_module(name), model("model",plan), want(expected) {
    model.clk(clk); model.rst_bar(rst_bar);
    SC_THREAD(monitor);
    sensitive << clk.pos();
    reset_signal_is(rst_bar,false);
  }

  unsigned expected_op(char code) {
    switch (code) {
    case 'l': return (write_lo<<8)|0xb2;
    case 'h': return (write_hi<<8)|0xa1;
    case 'r': return read_lo<<8;
    case 'R': return read_hi<<8;
    case 'm': return (merge_hi<<8)|0xa1;
    case 'c': return mirror_hi<<8;
    default: return 0;
    }
  }

  void monitor() {
    wait(); wait();
    audit fine(want.prior_store), whole(want.prior_store);
    for (int t=1; t<=9; ++t) {
      const unsigned cmd=fire(model.bus) ? model.bus.dat.read().to_uint() : 0;
      const bool sync=model.gate.vld && model.gate.rdy;
      check(cmd==expected_op(want.ops[t-1]), "unexpected mapped transaction");
      check(model.gate.vld.read()==(t>=5 && (!want.sync_edge || t<=want.sync_edge)),
            "wrong sync offer");
      check(sync==(t==want.sync_edge), "sync edge");
      if (sync) fine.complete(t);
      // Finer cut after the sync but before this edge's RAM update.
      if (sync && want.prior_store)
        check(fine.stored==1 && fine.reason==audit::ok, "premature deadline");
      wait(100,SC_PS);
      const unsigned committed=model.retired.read().to_uint();
      check(committed==cmd, "accepted request did not retire");
      fine.effect(committed>>8,t);
      fine.close_cycle(t);
      // Separate carrier. Inspect the entire edge in the opposite visit order.
      whole.effect(cmd>>8,t);
      if (sync) whole.complete(t);
      whole.close_cycle(t);
      const bool failed=want.reject_edge && t>=want.reject_edge;
      check(fine.reason==(failed ? want.why : audit::ok), "wrong verdict at cycle close");
      check(fine.first_bad==(failed ? want.reject_edge : 0), "wrong first rejection");
      check(whole.reason==fine.reason && whole.first_bad==fine.first_bad &&
            whole.stored==fine.stored && whole.loaded==fine.loaded, "carrier mismatch");
      if (t==4 && want.prior_store) check(model.ram.read()==0x12b2, "low store");
      if (t==5 && want.ops[4]=='h') check(model.ram.read()==0xa1b2, "high store");
      wait();
    }
    check(model.ram.read()==want.ram && model.result.read()==want.result, "memory data");
    check(model.mirror.read()==(want.ops[5]=='c' ? 0xa1 : 0), "mirror data");
    std::cout << name() << "  effects=" << want.ops << "  sync=" << fine.sync_time
              << " (0 pending)  ";
    if (fine.first_bad) std::cout << "expected rejection at " << fine.first_bad;
    else std::cout << "accepted through 9";
    std::cout << "  both carriers agree\n";
    checked=true;
  }
  void trace(sc_trace_file *tf) { model.trace(tf,std::string(name())+"."); }
};

int sc_main(int argc,char **argv) {
  simulation sim(argc,argv);
  // Schedule fields: preceding store, high edge, peer edge, first read,
  // combined high operation, diagnostic copy. Zero means absent.
  Top pending("pending", {true,5,0,0,false,false},
              {"---lh----",0,true,audit::ok,0,0xa1b2,0});
  Top open("open_part", {true,0,0,0,false,false},
           {"---l-----",0,true,audit::ok,0,0x12b2,0});
  Top tie("tie", {true,5,5,0,false,false},
          {"---lh----",5,true,audit::ok,0,0xa1b2,0});
  Top late("late", {true,6,5,0,false,false},
           {"---l-h---",5,true,audit::missing,5,0xa1b2,0});
  Top missing("missing", {true,0,5,0,false,false},
              {"---l-----",5,true,audit::missing,5,0x12b2,0});
  Top copy("copy", {true,5,5,0,false,true},
           {"---lhc---",5,true,audit::ok,0,0xa1b2,0});
  Top early("load_pending", {false,0,7,5,false,false},
            {"----rR---",7,false,audit::early_read,5,0x1234,0x1234});
  Top same("load_tie", {false,0,5,5,false,false},
           {"----rR---",5,false,audit::early_read,5,0x1234,0x1234});
  Top after("load_after", {false,0,5,6,false,false},
            {"-----rR--",5,false,audit::ok,0,0x1234,0x1234});
  Top merged("merged", {true,5,5,0,true,false},
             {"---lm----",5,true,audit::crossed,5,0xa1b2,0xa100});
  Top *all[]={&pending,&open,&tie,&late,&missing,&copy,&early,&same,&after,&merged};
  for (auto x:all) sim.bind(*x);
  sim.start(); sc_start(13,SC_NS);
  bool done=true;
  for (auto x:all) done &= x->checked;
  return sim.result(done);
}
