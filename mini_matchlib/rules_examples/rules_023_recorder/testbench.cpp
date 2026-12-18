#include "recorder.h"
#include "../rules_common/sim.h"

struct Top : sc_module {
  sc_in<bool> SC_NAMED(clk), SC_NAMED(rst_bar);
  dut SC_NAMED(source);
  msg_channel<word_t> SC_NAMED(bus);
  sc_signal<bool> SC_NAMED(ready);
  recorder<3> SC_NAMED(exact);
  recorder<2> SC_NAMED(small);
  recorder<3> alias;
  bool checked = false;

  template<unsigned N>
  void connect(recorder<N>& r) {
    r.clk(clk); r.rst_bar(rst_bar); r.ready(ready);
    r.vld(bus.vld); r.rdy(bus.rdy); r.dat(bus.dat);
  }

  SC_HAS_PROCESS(Top);
  explicit Top(sc_module_name name) : sc_module(name), alias("alias",true) {
    source.clk(clk); source.rst_bar(rst_bar); source.out1(bus);
    connect(exact); connect(small); connect(alias);
#ifndef __SYNTHESIS__
    bus.disable_spawn_in();
#endif
    SC_THREAD(sinks); sensitive << clk.pos(); reset_signal_is(rst_bar,false);
    SC_THREAD(monitor); sensitive << clk.pos(); reset_signal_is(rst_bar,false);
  }

  void sinks() {
    bus.rdy = false; ready = false;
    wait();
    bus.rdy = true;
    wait(4);
    ready = true;
  }

  unsigned expected[8] = {};
  template<unsigned N>
  bool intact(const recorder<N>& r,unsigned c,unsigned replay) {
    const unsigned n = r.used.read();
    if (r.overflow || n>N || n+unsigned(r.occupied)!=c-replay) return false;
    for (unsigned i=0; i<n; ++i)
      if (r.q[i].read()!=expected[replay+i]) return false;
    return !r.occupied || r.sample.read()==expected[c-1];
  }

  void monitor() {
    wait();
    wait();
    unsigned c=0, replay=0, lost_at=0, alias_at=0, head_error=0, peak=0;
    for (unsigned t=1; t<=14; ++t) {
      check(fire(bus)==(t<=8), "recorder changed input traffic");
      const bool take = ready && exact.used.read()!=0;
      check(take==(t>=5 && t<=12), "wrong replay opportunity");
      if (take) {
        check(replay<c && exact.q[0].read()==expected[replay], "wrong old replay head");
        check(alias.used.read()!=0, "alias changed count");
        if (alias.q[0].read()!=expected[replay] && !head_error) head_error = t;
        ++replay;
      }
      if (fire(bus)) {
        check(c<8 && bus.dat.read()==0x40u+c%4, "wrong observed word");
        if (c<8) expected[c] = 256*c + bus.dat.read().to_uint();
        ++c;
      }
      wait(100,SC_PS);
      check(exact.captures.read()==c && small.captures.read()==c && alias.captures.read()==c,
            "missed an observed occurrence");
      check(exact.replays.read()==replay && alias.replays.read()==replay, "replay counter");
      check(intact(exact,c,replay), "correct recorder lost a record");
      check(alias.used.read()+unsigned(alias.occupied)==c-replay && !alias.overflow,
            "alias control must preserve backlog");
      if (!intact(small,c,small.replays.read()) && !lost_at) lost_at = t;
      if (!intact(alias,c,replay) && !alias_at) alias_at = t;
      check(small.overflow.read()==(t>=4), "wrong overflow status");
      check(c-small.replays.read()==small.used.read()+unsigned(small.occupied)+(t>=4),
            "unexpected loss count");
      if (c-replay>peak) peak = c-replay;
      if (t<=12)
        std::cout << "edge " << t << "   captured=" << c << " replayed=" << replay
                  << "   queue+sample=" << exact.used << "+" << exact.occupied
                  << "   backlog=" << c-replay << "\n";
      wait();
    }
    check(c==8 && replay==8 && peak==4, "wrong full-stream counts");
    check(lost_at==4 && small.replays.read()==7, "missing overflow detection");
    check(alias_at==5 && head_error==9, "missing identity error");
    std::cout << "Expected evidence failures   overflow at " << lost_at
              << ", alias stored at " << alias_at << ", bad replay head at " << head_error
              << ". Last intact edges " << lost_at-1 << " and " << alias_at-1 << ".\n";
    checked = true;
  }

  template<unsigned N>
  void trace_rec(sc_trace_file *tf,const recorder<N>& r,const std::string& p) {
    sc_trace(tf,r.captures,p+".captured"); sc_trace(tf,r.replays,p+".replayed");
    sc_trace(tf,r.used,p+".used"); sc_trace(tf,r.occupied,p+".occupied");
    sc_trace(tf,r.sample,p+".sample"); sc_trace(tf,r.overflow,p+".overflow");
    for (unsigned i=0; i<N; ++i) sc_trace(tf,r.q[i],p+".q"+std::to_string(i));
  }

  void trace(sc_trace_file *tf) {
    trace_bus(tf,bus,"bus"); sc_trace(tf,ready,"replay_ready");
    trace_rec(tf,exact,"exact"); trace_rec(tf,small,"small"); trace_rec(tf,alias,"alias");
  }
};

int sc_main(int argc,char **argv) {
  simulation sim(argc,argv);
  Top top("top");
  sim.bind(top); sim.start();
  sc_start(18,SC_NS);
  return sim.result(top.checked);
}
