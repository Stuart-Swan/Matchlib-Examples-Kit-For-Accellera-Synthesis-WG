#include "dut.h"
#include "../rules_common/sim.h"

struct Top : sc_module {
  sc_in<bool> SC_NAMED(clk), SC_NAMED(rst_bar);
  msg_channel<word_t> SC_NAMED(result);
  sc_signal<bool> SC_NAMED(bad_read), SC_NAMED(bad_output);
  dut u;
  unsigned answer=99, observed=0;
  bool checked=false;

  SC_HAS_PROCESS(Top);
  Top(sc_module_name name,mapping m,unsigned x) : sc_module(name),u("u",m,x) {
    u.clk(clk); u.rst_bar(rst_bar); u.result(result);
    SC_THREAD(sink); sensitive << clk.pos(); reset_signal_is(rst_bar,false);
    SC_THREAD(monitor); sensitive << clk.pos(); reset_signal_is(rst_bar,false);
  }

  void sink() { result.reset_pop(); wait(); answer=result.pop().to_uint(); }

  void monitor() {
    bad_read=false; bad_output=false;
    wait(); wait();
    unsigned logical=5, stage=0;
    for (unsigned e=1;e<=9;++e) {
      const bool sync=u.fence.rdy.read() && u.fence.vld.read();
      check(fire(u.store)==(e==1) && sync==(e==3),"store/fence schedule");
      check(fire(u.address)==(e==4) && fire(u.reply)==(e==5),"load/return schedule");
      check(fire(result)==(e==6),"result schedule");
      if (fire(u.store)) {
        check(stage==0 && u.store.dat.read()==u.value,"store data");
        logical=u.store.dat.read().to_uint(); ++stage;
      }
      if (sync) { check(stage==1 && u.written.read(),"fence before write"); ++stage; }
      if (fire(u.address)) {
        check(stage==2 && u.address.dat.read()==0,"load outside ordered interval");
        ++stage;
      }
      if (fire(u.reply)) {
        check(stage==3,"unsolicited return");
        observed=u.reply.dat.read().to_uint();
        bad_read=(observed!=logical);      // Oracle uses only logical transactions.
        ++stage;
      }
      if (fire(result)) {
        check(stage==4 && result.dat.read()==(observed&1),"consumer ignored reply");
        bad_output=(result.dat.read()!=(logical&1)); ++stage;
      }
      wait(100,SC_PS);
      check(u.ram.read()==logical,"backing word");
      if (e>=4) check(u.hit.read()==(u.policy==update || u.policy==stale),"cache path");
      wait();
    }
    const bool wrong=u.policy==stale && logical!=5;
    check(stage==5 && observed==(wrong ? 5 : logical),"logical read value");
    check(bad_read.read()==wrong && bad_output.read()==(wrong && !(logical&1)),"detection");
    check(answer==(observed&1),"output delivery");
    std::cout << name() << " sync=3 store=" << logical << " read=" << observed
              << " result=" << answer << " read mismatch=" << bad_read.read()
              << " output mismatch=" << bad_output.read() << "\n";
    checked=true;
  }

  void trace(sc_trace_file *tf) {
    const std::string p=std::string(name())+".";
    trace_bus(tf,u.store,p+"store"); trace_bus(tf,u.address,p+"address");
    trace_bus(tf,u.reply,p+"reply"); trace_bus(tf,result,p+"result");
    sc_trace(tf,u.fence.rdy,p+"ready"); sc_trace(tf,u.fence.vld,p+"valid");
    sc_trace(tf,u.ram,p+"ram"); sc_trace(tf,u.line,p+"line");
    sc_trace(tf,u.valid,p+"line_valid"); sc_trace(tf,u.hit,p+"hit");
    sc_trace(tf,bad_read,p+"bad_read"); sc_trace(tf,bad_output,p+"bad_output");
  }
};

int sc_main(int argc,char **argv) {
  simulation sim(argc,argv);
  Top a("base",uncached,9), b("refetch",invalidate,9), c("hit",update,9),
      d("hidden",stale,9), f("visible",stale,8);
  sim.bind(a); sim.bind(b); sim.bind(c); sim.bind(d); sim.bind(f);
  sim.start(); sc_start(13,SC_NS);
  check(a.answer==d.answer && a.observed!=d.observed,"lossy output control");
  return sim.result(a.checked && b.checked && c.checked && d.checked && f.checked);
}
