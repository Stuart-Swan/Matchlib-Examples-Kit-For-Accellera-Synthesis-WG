#include "dut.h"
#include "../rules_common/sim.h"

struct Top : sc_module {
  sc_in<bool> SC_NAMED(clk), SC_NAMED(rst_bar);
  sc_signal<bool> SC_NAMED(resource);
  msg_channel<word_t> SC_NAMED(ph), SC_NAMED(pl), SC_NAMED(hi), SC_NAMED(lo);
  edge_fifo<2> high{"high"};
  edge_fifo<1> low{"low"};
  dut u;
  const bool intermittent;
  bool checked = false;

  SC_HAS_PROCESS(Top);
  Top(sc_module_name name,policy k,bool gaps=false)
    : sc_module(name),u("u",k),intermittent(gaps) {
    high.clk(clk); high.rst_bar(rst_bar); high.put(ph); high.get(hi);
    low.clk(clk); low.rst_bar(rst_bar); low.put(pl); low.get(lo);
    u.clk(clk); u.rst_bar(rst_bar); u.hi(hi); u.lo(lo); u.resource(resource);
    SC_THREAD(send_high); sensitive << clk.pos(); reset_signal_is(rst_bar,false);
    SC_THREAD(send_low); sensitive << clk.pos(); reset_signal_is(rst_bar,false);
    SC_THREAD(support); sensitive << clk.pos(); reset_signal_is(rst_bar,false);
    SC_THREAD(monitor); sensitive << clk.pos(); reset_signal_is(rst_bar,false);
  }

  void send_high() {
    ph.reset_push(); wait();
    for (unsigned i=0; ; ++i) ph.push(16+(i%2));
  }

  void send_low() {
    pl.reset_push(); wait();
    pl.push(91);
  }

  void support() {
    resource = false; wait();
    for (unsigned e=1; ; ++e) {
      resource = !intermittent || e%2==0;
      wait();
    }
  }

  void monitor() {
    wait(); wait();
    const unsigned target = u.kind==rotating ? 3 : u.kind==bounded ? 4 : 0;
    unsigned nh = 0, nl = 0, sent = 0, first = 0, eligible = 0, run = 0, longest = 0;
    for (unsigned e=1; e<=10; ++e) {
      const bool pre = lo.vld.read() && resource.read();
      check(pre==u.eligible.read(), "pre-grant support includes a grant");
      check(lo.vld.read()==(e>=2 && !nl), "lost low head");
      check(hi.vld.read()==(e>=2), "gap in high traffic");
      if (pre) { ++eligible; ++run; } else run = 0;
      if (run>longest) longest = run;
      if (fire(ph)) ++sent;
      check(fire(pl)==(e==1), "low admission");
      check(fire(lo)==(e==target) && u.grant_low.read()==fire(lo), "wrong low turn");
      check(fire(hi)==(e>=2 && e!=target), "missing or double grant");
      if (fire(lo)) {
        check(pre && lo.dat.read()==91, "unsupported low grant");
        ++nl; first = e;
      }
      if (fire(hi)) {
        check(hi.dat.read()==16+nh%2, "high FIFO order");
        ++nh;
      }
      wait(100,SC_PS);
      check(u.low_count.read()==nl && u.high_count.read()==nh, "post-grant veto");
      check(high.used.read()==sent-nh && low.used.read()==1-nl, "FIFO accounting");
      if (e>=2) check(u.taken.read()==(e==target ? 91u : 16+(nh-1)%2), "grant effect");
      wait();
    }
    check(first==target && nh+nl==9, "wrong service history");
    check(eligible==(target ? target-1 : intermittent ? 5u : 9u), "opportunity count");
    check(longest==(intermittent ? 1u : eligible), "continuous versus recurrent support");
    std::cout << name() << "   low eligible=" << eligible << " longest=" << longest
              << " low grant=" << first << " high grants=" << nh << "\n";
    checked = true;
  }

  void trace(sc_trace_file *tf) {
    const std::string p = std::string(name())+".";
    trace_bus(tf,ph,p+"ph"); trace_bus(tf,pl,p+"pl");
    trace_bus(tf,hi,p+"hi"); trace_bus(tf,lo,p+"lo");
    sc_trace(tf,resource,p+"resource"); sc_trace(tf,u.eligible,p+"eligible");
    sc_trace(tf,u.grant_low,p+"grant_low"); sc_trace(tf,u.taken,p+"taken");
    sc_trace(tf,u.high_count,p+"high_count"); sc_trace(tf,u.low_count,p+"low_count");
  }
};

int sc_main(int argc,char **argv) {
  simulation sim(argc,argv);
  Top a("rotate",rotating), b("burst",bounded), c("priority",fixed), d("gaps",fixed,true);
  sim.bind(a); sim.bind(b); sim.bind(c); sim.bind(d);
  sim.start(); sc_start(16,SC_NS);
  return sim.result(a.checked && b.checked && c.checked && d.checked);
}
