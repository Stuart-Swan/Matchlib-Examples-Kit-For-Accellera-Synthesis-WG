#include "dut.h"
#include "../rules_common/sim.h"

struct Top : sc_module {
  sc_in<bool> SC_NAMED(clk), SC_NAMED(rst_bar);
  msg_channel<word_t> SC_NAMED(tx), SC_NAMED(report);
  sc_signal<unsigned> SC_NAMED(first_bad);
  dut u;
  unsigned answer=0;
  bool checked=false;

  SC_HAS_PROCESS(Top);
  Top(sc_module_name name,behavior b,unsigned step=1) : sc_module(name),u("u",b,step) {
    u.clk(clk); u.rst_bar(rst_bar); u.tx(tx); u.report(report);
#ifndef __SYNTHESIS__
    tx.disable_spawn_in();
#endif
    SC_METHOD(ready); sensitive << rst_bar << u.remaining;
    SC_THREAD(sink); sensitive << clk.pos(); reset_signal_is(rst_bar,false);
    SC_THREAD(monitor); sensitive << clk.pos(); reset_signal_is(rst_bar,false);
  }

  void ready() { tx.rdy=rst_bar.read() && !u.remaining.read(); }
  void sink() { report.reset_pop(); wait(); answer=report.pop().to_uint(); }

  void monitor() {
    first_bad=0; wait(); wait();
    const bool stuck=u.mode==debit || u.mode==replenish;
    const unsigned done=stuck ? 0 : u.stride==1 ? 4 : 5;
    unsigned bad=0, failed=0, successes=0;
    for (unsigned e=1;e<=10;++e) {
      const bool try_now=(e-1)%u.stride==0 && (!done || e<=done) && (u.mode!=debit || e==1);
      check(tx.vld.read()==try_now && u.live.read()==(!done || e<=done),"attempt or live descriptor");
      if (try_now) check(tx.dat.read()==42,"descriptor data");
      const unsigned rank=u.remaining.read();
      check(tx.rdy.read()==(rank==0) && fire(tx)==(e==done),"guard and retirement");
      if (try_now && !fire(tx)) ++failed;
      successes+=fire(tx);
      check(fire(report)==(done && e==done+1),"one result after success");
      if (fire(report) && report.dat.read()!=42 && !bad) bad=e;
      wait(100,SC_PS);
      if (!bad && (u.key.read()!=7 || u.credit.read()!=(successes==0) ||
                   (rank && u.remaining.read()!=rank-1))) bad=e;
      first_bad=bad;
      check(u.misses.read()==failed && u.live.read()==(successes==0),"failed attempt retired work");
      check(u.remaining.read()==(u.mode==replenish ? 3 : e<3 ? 3-e : 0),"guard progress");
      wait();
    }
    const unsigned expected=u.mode==normal ? 0 : u.mode==visible_count ? 5 : 1;
    check(bad==expected && successes==unsigned(!stuck),"logical retry classification");
    check(answer==(stuck ? 0u : u.mode==visible_count ? 45u : 42u),"post-success use");
    std::cout << name() << " misses=" << failed << " success edge=" << done
              << " result=" << answer << " first error=" << bad << "\n";
    checked=true;
  }

  void trace(sc_trace_file *tf) {
    const std::string p=std::string(name())+".";
    trace_bus(tf,tx,p+"tx"); trace_bus(tf,report,p+"report");
    sc_trace(tf,u.key,p+"key"); sc_trace(tf,u.remaining,p+"remaining");
    sc_trace(tf,u.misses,p+"misses"); sc_trace(tf,u.live,p+"live");
    sc_trace(tf,u.credit,p+"credit"); sc_trace(tf,first_bad,p+"first_bad");
  }
};

int sc_main(int argc,char **argv) {
  simulation sim(argc,argv);
  Top a("dense",normal), b("sparse",normal,2), c("changed",rekey), d("lost",debit),
      e("reset_rank",replenish), f("visible",visible_count);
  Top *trials[]={&a,&b,&c,&d,&e,&f};
  for (Top *t:trials) sim.bind(*t);
  sim.start(); sc_start(15,SC_NS);
  bool ok=true;
  for (Top *t:trials) ok=ok && t->checked;
  return sim.result(ok);
}
