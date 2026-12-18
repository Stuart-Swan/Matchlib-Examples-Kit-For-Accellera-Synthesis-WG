#include "dut.h"
#include "../rules_common/memory_audit.h"

enum reset_scope { local, remote, none };

struct Top : sc_module {
  sc_in<bool> SC_NAMED(clk), SC_NAMED(rst_bar);
  sc_signal<bool> SC_NAMED(local_rst), SC_NAMED(remote_rst);
  dut model;
  const reset_scope scope;
  const bool canceled, rejected;
  bool checked=false;

  SC_HAS_PROCESS(Top);
  Top(sc_module_name name, bool unary, reset_scope which, priority_rule rule,
      bool expect_cancel=false, bool expect_rejection=false)
    : sc_module(name), model("model",unary,rule), scope(which),
      canceled(expect_cancel), rejected(expect_rejection) {
    model.clk(clk); model.rst_bar(rst_bar);
    model.owner_reset(local_rst); model.other_reset(remote_rst);
    SC_THREAD(stimulus);
    sensitive << clk.pos();
    reset_signal_is(rst_bar,false);
    SC_THREAD(monitor);
    sensitive << clk.pos();
    reset_signal_is(rst_bar,false);
  }

  void stimulus() {
    local_rst=false; remote_rst=false;
    wait();
    wait(4);
    local_rst=scope==local;
    remote_rst=scope==remote;
    wait();
    local_rst=false; remote_rst=false;
  }

  void monitor() {
    wait(); wait();
    fence_audit old(true), fresh(true);
    const bool restart=scope==local;
    for (int t=1; t<=10; ++t) {
      const bool reset=local_rst.read(), new_key=model.next_epoch.read();
      check(reset==(restart && t==5) && remote_rst.read()==(scope==remote && t==5),
            "reset pulse");
      check(new_key==(restart && t>5), "wrong pre-edge owner epoch");
      check((model.phase.read()==dut::pending)==(t==4), "missing pending occurrence");
      const bool pair=model.gate.vld && model.gate.rdy;
      const bool target=t==5 || (restart && t==8);
      const bool release=target && !(t==5 && canceled);
      check(model.gate.vld.read()==(!model.unary && (t==4 || release)), "sync offer");
      check(model.gate.rdy.read()==(!model.unary && target), "sync peer");
      const unsigned cmd=fire(model.bus) ? model.bus.dat.read().to_uint() : 0;
      unsigned expected=0;
      if (t==3) expected=(write_lo<<8)|0xb2;
      if (t==5 && !rejected && !canceled) expected=(write_hi<<8)|0xa1;
      if (restart && t==7) expected=(write_lo<<8)|0xd4;
      if (restart && t==8) expected=(write_hi<<8)|0xc3;
      check(cmd==expected,"store priority or byte");
      wait(100,SC_PS);
      check(model.retired.read()==cmd, "RAM retirement");
      check(model.unary_done.read()==(model.unary && release), "SP6 unary target");
      check((pair || model.unary_done.read())==release, "missing or extra completion");
      check((model.other_count.read()==0)==(scope==remote && t==5), "other reset domain");
      // Sample the key before any epoch update. Close it even when the
      // operational controller has already advanced to the new epoch.
      fence_audit& a=new_key ? fresh : old;
      if (pair || model.unary_done.read()) a.complete(t);
      else if (reset) a.cancel();
      a.effect(model.retired.read().to_uint()>>8,t);
      a.close_cycle(t);
      check(old.sync_time==((!canceled && t>=5) ? 5 : 0), "old clock was lost or invented");
      check(old.canceled==(canceled && t>=5), "wrong disposition");
      check(old.first_bad==((rejected && t>=5) ? 5 : 0), "wrong old deadline");
      check(old.reason==((rejected && t>=5) ? fence_audit::missing : fence_audit::ok),
            "wrong old verdict");
      check(fresh.sync_time==((restart && t>=8) ? 8 : 0) && !fresh.first_bad,
            "wrong new occurrence");
      if (t==5) check(model.ram.read()==((canceled || rejected) ? 0x12b2 : 0xa1b2),
                      "ending-epoch RAM");
      wait();
    }
    check(model.ram.read()==(restart ? 0xc3d4 : 0xa1b2), "final RAM");
    check(old.stored==((canceled || rejected) ? 1u : 3u) &&
          fresh.stored==(restart ? 3u : 0u), "cross-epoch effect attribution");
    std::cout << name() << "  old=" << old.sync_time << "  new=" << fresh.sync_time
              << " (0 absent)  canceled=" << old.canceled
              << (old.first_bad ? "  expected rejection on 5" : "  accepted") << "\n";
    checked=true;
  }

  void trace(sc_trace_file *tf) {
    const std::string p=std::string(name())+".";
    model.trace(tf,p);
    sc_trace(tf,local_rst,p+"local_reset"); sc_trace(tf,remote_rst,p+"remote_reset");
    sc_trace(tf,model.other_count,p+"other_count"); sc_trace(tf,model.phase,p+"phase");
    sc_trace(tf,model.next_epoch,p+"epoch"); sc_trace(tf,model.unary_done,p+"unary_done");
  }
};

int sc_main(int argc, char **argv) {
  simulation sim(argc,argv);
  Top a("pair_cancel",false,local,reset_only,true), b("pair_keep",false,local,finish_both);
  Top c("pair_drop",false,local,drop_byte,false,true), d("pair_remote",false,remote,reset_only);
  Top e("pair_clean",false,none,reset_only);
  Top f("wait_cancel",true,local,reset_only,true), g("wait_keep",true,local,finish_both);
  Top h("wait_drop",true,local,drop_byte,false,true), i("wait_remote",true,remote,reset_only);
  Top j("wait_clean",true,none,reset_only);
  Top *all[]={&a,&b,&c,&d,&e,&f,&g,&h,&i,&j};
  for (auto x:all) sim.bind(*x);
  sim.start(); sc_start(14,SC_NS);
  bool done=true;
  for (auto x:all) done &= x->checked;
  return sim.result(done);
}
