#include "dut.h"
#include "../rules_common/sim.h"

enum trial { complete, stop_log, test_end, reader_exit, assumption, implementation, no_site };
enum reason { ok, protection, service, conformance, exposure };

struct Top : sc_module {
  sc_in<bool> SC_NAMED(clk), SC_NAMED(rst_bar);
  msg_channel<word_t> SC_NAMED(put), SC_NAMED(head), SC_NAMED(report);
  sc_signal<bool> SC_NAMED(trigger), SC_NAMED(ended), SC_NAMED(exited), SC_NAMED(recording);
  sc_signal<unsigned> SC_NAMED(history), SC_NAMED(record), SC_NAMED(diagnosis);
  edge_fifo<2> fifo{"fifo"};
  const trial which;
  dut u;
  bool checked=false;

  SC_HAS_PROCESS(Top);
  Top(sc_module_name name,trial t) : sc_module(name),which(t),u("u",t!=no_site) {
    fifo.clk(clk); fifo.rst_bar(rst_bar); fifo.put(put); fifo.get(head);
    u.clk(clk); u.rst_bar(rst_bar); u.data(put); u.report(report);
    u.trigger(trigger); u.ended(ended);
#ifndef __SYNTHESIS__
    head.disable_spawn_in(); report.disable_spawn_in();
#endif
    SC_THREAD(accept); sensitive << clk.pos(); reset_signal_is(rst_bar,false);
    SC_THREAD(reader); sensitive << clk.pos(); reset_signal_is(rst_bar,false);
    SC_THREAD(monitor); sensitive << clk.pos(); reset_signal_is(rst_bar,false);
  }

  void accept() {
    report.rdy=false; ended=false; recording=true; wait(); wait(2);
    report.rdy=true;
    do { wait(); } while (!report.vld.read());
    report.rdy=false;
    if (which==stop_log || which==test_end) recording=false;
    if (which==test_end) ended=true;       // Absorbing end for this trial only.
  }
  void reader() {
    head.rdy=false; exited=false; wait(); wait(3);
    if (ended.read()) return;
    if (which==reader_exit) { exited=true; return; }
    do { wait(); } while (!trigger.read());
    if (which==assumption || which==implementation) {
      while (true) wait();                // Live but ignores the actual trigger.
    }
    head.rdy=true;
    do { wait(); } while (!head.vld.read());
    head.rdy=false;
  }

  void monitor() {
    history=0; record=0; diagnosis=ok;
    unsigned h=0, log=0, fault=0;
    reason why=ok;
    bool due=false;
    wait(); wait();
    for (unsigned e=1;e<=9;++e) {
      const bool success=which==complete || which==stop_log;
      check(fire(put)==(e<=2) && (e>2 || put.dat.read()==9+e), "data admission");
      check(fire(report)==(e==3) && (e!=3 || report.dat.read()==99), "R acceptance");
      check(trigger.read()==(e==5 && which!=test_end && which!=no_site), "trigger schedule");
      check(fire(head)==(success && e==6), "trailing Pop");
      check(head.vld.read()==(e>=2), "data loss");
      if (e>=2) check(head.dat.read()==(success && e>6 ? 11 : 10), "oldest word");
      if (fire(put)) h|=e==1 ? 1 : 2;
      if (fire(report)) h|=4;
      if (fire(head)) h|=8;
      if (recording.read()) log=h;
      history=h; record=log;
      if (!fault && (h&4) && !(h&8)) {
        if (ended.read() || exited.read()) why=protection;
        else if (e==5 && !trigger.read()) why=exposure;
        else if (due && !head.rdy.read()) why=which==assumption ? service : conformance;
        if (why!=ok) fault=e;
      }
      due=trigger.read();
      diagnosis=why;
      wait(100,SC_PS);
      check(fifo.used.read()==(e==1 || (success && e>=6) ? 1u : 2u), "FIFO contents");
      check(ended.read()==(e>=3 && which==test_end), "terminal flag");
      check(exited.read()==(e>=3 && which==reader_exit), "reader exit");
      check(recording.read()==(e<3 || (which!=test_end && which!=stop_log)), "recording state");
      wait();
    }
    const reason expected[]={ok,ok,protection,protection,service,conformance,exposure};
    const unsigned edge[]={0,0,4,4,6,6,5};
    const unsigned actual=which==complete || which==stop_log ? 15 : 7;
    check(h==actual && log==(which==stop_log ? 7u : actual), "recording confused with model");
    check(why==expected[which] && fault==edge[which], "incorrect classification");
    std::cout << name() << "   R=3 history=" << h << " record=" << log
              << " diagnosis=" << why << " first observed=" << fault << "\n";
    checked=true;
  }

  void trace(sc_trace_file *tf) {
    const std::string p=std::string(name())+".";
    trace_bus(tf,put,p+"put"); trace_bus(tf,head,p+"head"); trace_bus(tf,report,p+"report");
    sc_trace(tf,trigger,p+"trigger"); sc_trace(tf,ended,p+"ended"); sc_trace(tf,exited,p+"exited");
    sc_trace(tf,recording,p+"recording"); sc_trace(tf,history,p+"history");
    sc_trace(tf,record,p+"record"); sc_trace(tf,diagnosis,p+"diagnosis");
    sc_trace(tf,fifo.used,p+"used");
  }
};

int sc_main(int argc,char **argv) {
  simulation sim(argc,argv);
  Top a("normal",complete), b("log_only",stop_log), c("end",test_end), d("exit",reader_exit);
  Top e("assumed",assumption), f("required",implementation), g("no_trigger",no_site);
  Top* trials[]={&a,&b,&c,&d,&e,&f,&g};
  for (auto t:trials) sim.bind(*t);
  sim.start(); sc_start(13,SC_NS);
  bool checked=true;
  for (auto t:trials) checked &= t->checked;
  return sim.result(checked);
}
