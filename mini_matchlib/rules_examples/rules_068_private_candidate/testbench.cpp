#include <vector>
#include "dut.h"
#include "../rules_common/sim.h"

struct Top : sc_module {
  sc_in<bool> SC_NAMED(clk), SC_NAMED(rst_bar);
  sc_signal<bool> SC_NAMED(local_bar), SC_NAMED(peek), SC_NAMED(take);
  sc_signal<unsigned> SC_NAMED(epoch), SC_NAMED(fault);
  msg_channel<word_t> SC_NAMED(put), SC_NAMED(head), SC_NAMED(out);
  edge_fifo<> fifo{"fifo"};
  dut u;
  const bool reset_case;
  const unsigned replacement;
  unsigned result = 0, bad = 0;
  // Complete settled bus samples and source-visible milestones.
  std::vector<unsigned> history;
  bool checked = false, received = false;

  SC_HAS_PROCESS(Top);
  Top(sc_module_name name,strategy m,bool reset,unsigned data=9)
    : sc_module(name),u("u",m),reset_case(reset),replacement(data) {
    fifo.clk(clk); fifo.rst_bar(local_bar); fifo.put(put); fifo.get(head);
    u.clk(clk); u.rst_bar(local_bar); u.peek(peek); u.take(take);
    u.epoch(epoch); u.head(head); u.out(out);
#ifndef __SYNTHESIS__
    put.disable_spawn_out(); out.disable_spawn_in();
#endif
    SC_THREAD(control); sensitive << clk.pos(); reset_signal_is(rst_bar,false);
    SC_THREAD(source); sensitive << clk.pos(); reset_signal_is(local_bar,false);
    SC_THREAD(sink); sensitive << clk.pos(); reset_signal_is(local_bar,false);
    SC_THREAD(monitor); sensitive << clk.pos(); reset_signal_is(rst_bar,false);
  }

  void control() {
    local_bar = false; peek = false; take = false; epoch = 1;
    wait();
    // Release the island here. Edge 1 initializes its threads. All
    // measured events below count from this same global clock.
    for (unsigned e=1; e<=11; ++e) {
      peek = e==3; take = e==6;
      local_bar = !(reset_case && e==4);
      epoch = reset_case && e>4 ? 2 : 1;
      wait();
    }
  }

  void source() {
    put.vld = false; put.dat = 0;
    wait();
    put.dat = epoch.read()==1 ? 9 : replacement;
    put.vld = true;
    do { wait(); } while (!put.rdy.read());
    put.vld = false;
    while (true) wait();  // Remain sensitive to an affecting RESET.
  }

  void sink() {
    out.rdy = false;
    wait();
    out.rdy = true;
    do { wait(); } while (!out.vld.read());
    result = out.dat.read().to_uint(); received = true;
    out.rdy = false;
    while (true) wait();
  }

  void monitor() {
    fault = 0;
    wait(); wait();
    const bool has_candidate = u.mode!=baseline;
    const bool stale = u.mode==bits_only && reset_case && replacement==9;
    const unsigned x = reset_case ? replacement : 9;
    unsigned identity = 0;
    for (unsigned e=1; e<=11; ++e) {
      check(local_bar.read()!=bool(reset_case && e==4), "reset scope");
      check(fire(put)==(e==2 || (reset_case && e==6)), "unexpected admission");
      if (fire(put)) {
        check(put.dat.read()==(e==2 ? 9u : x), "input data");
        identity = e==2 ? 1 : 2;             // From the actual Push history
      }
      check(head.rdy.read()==(e==7) && fire(head)==(e==7), "early or lost Pop");
      if (fire(head)) check(head.dat.read()==x, "Pop data");
      check(out.vld.read()==(e==9) && fire(out)==(e==9), "report edge");
      if (fire(out)) check(out.dat.read()==2*x+1, "report data");
      for (auto c : {&put,&head,&out}) {
        history.push_back(c->vld.read());
        history.push_back(c->rdy.read());
        history.push_back(c->dat.read().to_uint());
      }
      history.push_back(fifo.used.read());
      history.push_back(u.returned.read());
      history.push_back(u.evaluated.read());
      if (!local_bar.read()) identity = 0;
      wait(100,SC_PS);
      const bool occupied = e>=2 && e<7 && !(reset_case && e>=4 && e<6);
      check(fifo.used.read()==unsigned(occupied), "private computation changed inventory");
      if (occupied) check(fifo.data[0].read()==(e<6 ? 9u : x), "head changed");
      const bool retained = has_candidate && e>=3;
      check(u.valid.read()==(retained && !(reset_case && e>=4)), "candidate lifetime");
      if (retained) {
        check(u.key.read()==9 && u.candidate.read()==19 && u.tag.read()==1,
              "candidate bits or original identity changed");
      }
      check(u.returned.read()==(e>=7) && u.evaluated.read()==(e>=8), "source progress");
      if (e>=7) check(u.operand.read()==x && u.writer.read()==identity, "Pop binding");
      if (e==8 && (u.used_tag.read()!=identity || (u.reused.read() && !u.valid.read()))) bad = e;
      fault = bad;
      check(u.reused.read()==(e>=8 && ((has_candidate && !reset_case) || stale)), "reuse path");
      wait();
    }
    check(bad==(stale ? 8u : 0u), "writer or reset violation");
    check(received && result==2*x+1, "missing or incorrect result");
    std::cout << name() << "   Pop writer=" << identity << " used=" << u.used_tag.read()
              << " reuse=" << u.reused.read() << " result=" << result << " first fault=" << bad << "\n";
    checked = true;
  }

  void trace(sc_trace_file *tf) {
    const std::string p = std::string(name())+".";
    trace_bus(tf,put,p+"put"); trace_bus(tf,head,p+"head"); trace_bus(tf,out,p+"out");
    sc_trace(tf,local_bar,p+"local_bar"); sc_trace(tf,epoch,p+"epoch");
    sc_trace(tf,fifo.used,p+"occupancy"); sc_trace(tf,u.valid,p+"valid");
    sc_trace(tf,u.candidate,p+"candidate"); sc_trace(tf,u.tag,p+"tag");
    sc_trace(tf,u.returned,p+"returned"); sc_trace(tf,u.evaluated,p+"evaluated");
    sc_trace(tf,u.reused,p+"reused"); sc_trace(tf,u.writer,p+"writer");
    sc_trace(tf,u.used_tag,p+"used_tag"); sc_trace(tf,fault,p+"fault");
  }
};

int sc_main(int argc,char **argv) {
  simulation sim(argc,argv);
  Top a("plain",baseline,false), b("reuse",guarded,false);
  Top c("reset",guarded,true), d("stale",bits_only,true), f("different",guarded,true,12);
  sim.bind(a); sim.bind(b); sim.bind(c); sim.bind(d); sim.bind(f);
  sim.start(); sc_start(17,SC_NS);
  check(a.history==b.history, "private work affected the operational trace");
  check(c.history==d.history, "stale control should have identical pins");
  check(a.result==b.result && c.result==d.result && c.bad!=d.bad, "equal data control");
  return sim.result(a.checked && b.checked && c.checked && d.checked && f.checked);
}
