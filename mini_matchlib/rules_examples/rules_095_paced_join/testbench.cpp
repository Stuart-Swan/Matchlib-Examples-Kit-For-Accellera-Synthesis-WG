#include "dut.h"
#include "../rules_common/sim.h"
#include <connections_rand_stall.h>
#include <array>

constexpr unsigned count_pairs=64, horizon=410;

// Only delay a NEW offer. After an offer the driver waits for a handshake.
// A deterministic first gap guarantees at least one asymmetric arrival
// and one stalled output. Subsequent gaps are bounded pacer samples.
struct Top : sc_module {
  sc_in<bool> SC_NAMED(clk), SC_NAMED(rst_bar);
  msg_channel<word_t> SC_NAMED(a), SC_NAMED(b);
  msg_channel<packet_t> SC_NAMED(out);
  dut u{"u"};
  const bool paced;
  bool checked=false;
  unsigned last=0;
  std::array<unsigned,horizon> offers{};
  std::array<unsigned,count_pairs> data{};

  SC_HAS_PROCESS(Top);
  Top(sc_module_name name,bool vary) : sc_module(name),paced(vary) {
    u.clk(clk); u.rst_bar(rst_bar); u.a(a); u.b(b); u.out(out);
#ifndef __SYNTHESIS__
    a.disable_spawn_out(); b.disable_spawn_out(); out.disable_spawn_in();
#endif
    SC_THREAD(left); sensitive << clk.pos(); reset_signal_is(rst_bar,false);
    SC_THREAD(right); sensitive << clk.pos(); reset_signal_is(rst_bar,false);
    SC_THREAD(sink); sensitive << clk.pos(); reset_signal_is(rst_bar,false);
    SC_THREAD(monitor); sensitive << clk.pos(); reset_signal_is(rst_bar,false);
  }

  void pause_before(pacer_v2& pacer,unsigned j,unsigned first_gap) {
    if (!paced) return;
    unsigned n=0;
    if (j==0) n=first_gap;
    else while (n<4 && pacer.tic()) ++n;
    if (n) wait(n);
  }

  void source(msg_channel<word_t>& port,bool x) {
    pacer_v2 pacer(0.52f,0.68f);
    pacer.gen1.pathname=x ? "stream.left" : "stream.right";
    port.vld=false; port.dat=0; wait();
    for (unsigned k=0;k<count_pairs;++k) {
      pause_before(pacer,k,x ? 2 : 0);
      port.dat=x ? 13+9*k : (0xa5u^k);
      port.vld=true;
      do { wait(); } while (!port.rdy.read());
      port.vld=false;
    }
  }
  void left() { source(a,true); }
  void right() { source(b,false); }

  void sink() {
    pacer_v2 pacer(0.52f,0.68f);
    pacer.gen1.pathname="stream.sink";
    out.rdy=false; wait();
    for (unsigned k=0;k<count_pairs;++k) {
      pause_before(pacer,k,5);
      out.rdy=true;
      do { wait(); } while (!out.vld.read());
      out.rdy=false;
    }
  }

  void monitor() {
    wait(); wait();
    unsigned made=0, sent=0, held=0, single=0, saved=0;
    bool keep_a=false,keep_b=false,keep_sink=false;
    for (unsigned e=1;e<=horizon;++e) {
      const bool av=a.vld.read(), bv=b.vld.read(), ready=out.rdy.read();
      const bool full=made!=sent;
      const bool take=av && bv && !full, put=full && ready;
      offers[e-1]=unsigned(av)+2*unsigned(bv)+4*unsigned(ready);
      check((!keep_a || av) && (!keep_b || bv) && (!keep_sink || ready), "withdrawal");
      check(a.rdy.read()==(!full && bv) && b.rdy.read()==(!full && av), "join equation");
      if (av) check(made<count_pairs && a.dat.read()==((13+9*made)&255), "left byte");
      if (bv) check(made<count_pairs && b.dat.read()==(0xa5u^made), "right byte");
      check(fire(a)==take && fire(b)==take, "partial retirement");
      check(out.vld.read()==full && fire(out)==put, "result register");
      if (full) check(out.dat.read()==saved, "lost or changed result");
      if (put) {
        if (sent<count_pairs) data[sent]=out.dat.read().to_uint();
        ++sent; last=e;
      }
      if (take) {
        saved=256*a.dat.read().to_uint()+b.dat.read().to_uint();
        ++made;
      }
      held+=full && !ready; single+=av!=bv;
      keep_a=av && !take; keep_b=bv && !take; keep_sink=ready && !put;
      if (!paced && e<=128) check(take==(e%2==1) && put==(e%2==0), "baseline rate");
      wait();
    }
    check(made==count_pairs && sent==made && !keep_a && !keep_b && !keep_sink, "drain");
    check(paced ? (held && single && last>128) : (!held && !single && last==128), "coverage");
    std::cout << name() << "   matched pairs=" << sent << " one input=" << single
              << " output held=" << held << " last=" << last << "\n";
    checked=true;
  }

  void trace(sc_trace_file *tf) {
    const std::string p=std::string(name())+".";
    trace_bus(tf,a,p+"a"); trace_bus(tf,b,p+"b"); trace_bus(tf,out,p+"out");
  }
};

int sc_main(int argc,char **argv) {
  simulation sim(argc,argv);
  Top base("base",false), paced("paced",true), replay("replay",true);
  sim.bind(base); sim.bind(paced); sim.bind(replay);
  sim.start(); sc_start(int(horizon)+6,SC_NS);
  check(base.data==paced.data && paced.data==replay.data, "ordered packet sequence");
  check(base.offers!=paced.offers && paced.offers==replay.offers, "same-seed replay");
  return sim.result(base.checked && paced.checked && replay.checked);
}
