#include "dut.h"
#include "../rules_common/sim.h"

struct Top : sc_module {
  sc_in<bool> SC_NAMED(clk), SC_NAMED(rst_bar);
  msg_channel<word_t> SC_NAMED(a), SC_NAMED(b), SC_NAMED(da), SC_NAMED(db);
  edge_fifo<> fa{"fa"}, fb{"fb"};
  dut u;
  bool checked = false;

  SC_HAS_PROCESS(Top);
  Top(sc_module_name name,bool poll) : sc_module(name),u("u",poll) {
    fa.clk(clk); fa.rst_bar(rst_bar); fa.put(a); fa.get(da);
    fb.clk(clk); fb.rst_bar(rst_bar); fb.put(b); fb.get(db);
    u.clk(clk); u.rst_bar(rst_bar); u.a(a); u.b(b);
#ifndef __SYNTHESIS__
    da.disable_spawn_in(); db.disable_spawn_in();
#endif
    SC_THREAD(drain); sensitive << clk.pos(); reset_signal_is(rst_bar,false);
    SC_THREAD(monitor); sensitive << clk.pos(); reset_signal_is(rst_bar,false);
  }

  void drain() {
    da.rdy = false; db.rdy = false;
    wait();
    for (unsigned e=1; e<=8; ++e) {
      da.rdy = e==4 || e==6; db.rdy = e==6;
      wait();
    }
  }

  void monitor() {
    wait(); wait();
    const bool poll = u.with_poll;
    for (unsigned e=1; e<=8; ++e) {
      const bool pending = e>=(poll ? 2u : 3u) && e<=5;
      check(u.reached.read()==(e>=2 && e<=5), "q1 reach");
      check(a.vld.read()==(e==1 || pending), "q1 request interval");
      if (pending) check(a.dat.read()==42, "q1 descriptor");
      check(b.vld.read()==(poll && e==2) && fire(b)==b.vld.read(), "q0 transfer");
      check(u.front.read()==pending, "blocking frontier");
      check(u.blocked.read()==(pending && e<5), "wrong activation or release");
      check((u.wrong.read()!=u.blocked.read())==(e==2), "min-first diagnostic");
      if (e==2) {
        check(!a.rdy.read() && b.rdy.read(), "setup occupancy");
        check(!u.success.read(), "poll realized before its handshake");
        std::cout << name() << "   e2 front=" << u.front.read()
                  << " blocked=" << u.blocked.read() << " min-first=" << u.wrong.read()
                  << " q0 transfer=" << fire(b) << "\n";
      }
      check(fire(a)==(e==1 || e==5), "A acceptance");
      check(fire(da)==(e==4 || e==6), "A drain");
      if (fire(da)) check(da.dat.read()==(e==4 ? 17 : 42), "A order");
      check(fire(db)==(poll && e==6), "B drain");
      if (fire(db)) check(db.dat.read()==23, "B payload");
      wait(100,SC_PS);
      check(u.success.read()==(poll && e>=2), "lost q0 result");
      check(fa.used.read()==unsigned(e<=3 || e==5), "A occupancy");
      check(fb.used.read()==unsigned(poll && e>=2 && e<=5), "B occupancy");
      wait();
    }
    checked = true;
  }

  void trace(sc_trace_file *tf) {
    const std::string p = std::string(name())+".";
    trace_bus(tf,a,p+"a"); trace_bus(tf,b,p+"b");
    trace_bus(tf,da,p+"da"); trace_bus(tf,db,p+"db");
    sc_trace(tf,u.reached,p+"reached"); sc_trace(tf,u.front,p+"front");
    sc_trace(tf,u.blocked,p+"blocked"); sc_trace(tf,u.wrong,p+"min_first");
    sc_trace(tf,u.success,p+"success");
  }
};

int sc_main(int argc,char **argv) {
  simulation sim(argc,argv);
  Top a("defer",false), b("poll",true);
  sim.bind(a); sim.bind(b); sim.start(); sc_start(14,SC_NS);
  return sim.result(a.checked && b.checked);
}
