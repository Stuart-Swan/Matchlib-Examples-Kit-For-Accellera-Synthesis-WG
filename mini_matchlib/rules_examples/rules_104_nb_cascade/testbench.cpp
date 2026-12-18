#include "dut.h"
#include "../rules_common/sim.h"

struct Top : sc_module {
  sc_in<bool> SC_NAMED(clk), SC_NAMED(rst_bar);
  msg_channel<word_t> SC_NAMED(a), SC_NAMED(b), SC_NAMED(result);
  sc_signal<bool> SC_NAMED(violation);
  dut u;
  const bool offer_a;
  const unsigned b_edge;                 // 0 means no B offer.
  unsigned answer=255;
  bool checked=false;

  SC_HAS_PROCESS(Top);
  Top(sc_module_name name,design d,bool left,unsigned right)
    : sc_module(name),u("u",d),offer_a(left),b_edge(right) {
    u.clk(clk); u.rst_bar(rst_bar); u.a(a); u.b(b); u.result(result);
    SC_THREAD(left_source); sensitive << clk.pos(); reset_signal_is(rst_bar,false);
    SC_THREAD(right_source); sensitive << clk.pos(); reset_signal_is(rst_bar,false);
    SC_THREAD(sink); sensitive << clk.pos(); reset_signal_is(rst_bar,false);
    SC_THREAD(monitor); sensitive << clk.pos(); reset_signal_is(rst_bar,false);
  }

  void left_source() { a.reset_push(); wait(); if (offer_a) a.push(0xa1); }
  void right_source() {
    b.reset_push(); wait();
    if (!b_edge) return;
    if (b_edge>1) wait(b_edge-1);
    b.push(0xb2);
  }
  void sink() { result.reset_pop(); wait(); answer=result.pop().to_uint(); }

  void monitor() {
    violation=false;
    wait(); wait();
    const bool one=u.kind==atomic_choice;
    const unsigned last=(u.kind==registered && !offer_a) ? 2 : 1;
    const bool win_b=!offer_a && b_edge && b_edge<=last;
    const unsigned expected=offer_a ? 0xa1 : win_b ? 0xb2 : 0;
    unsigned miss=0, attempts=0, transfers=0;
    for (unsigned e=1;e<=5;++e) {
      const bool pa=u.poll_a.read(), pb=u.poll_b.read(), arb=u.choose.read();
      check(pa==(!one && e==1) && pb==(!one && !offer_a && e==last),"poll records");
      check(arb==(one && e==1),"multi-way decision record");
      check(a.rdy.read()==(e==1) && b.rdy.read()==(!offer_a && e==last),"request masks");
      check(b.vld.read()==(b_edge && e>=b_edge && (!win_b || e<=last)),"B offer lifetime");
      if (pa && !fire(a)) miss=e;
      if (pb) {
        check(miss!=0,"B decision without A miss");
        if (e<=miss) violation=true;       // Depends on that returned status.
      }
      attempts+=unsigned(pa)+unsigned(pb)+unsigned(arb);
      check(!(fire(a) && fire(b)),"two winners");
      check(fire(a)==(offer_a && e==1) && fire(b)==(win_b && e==last),"input choice");
      transfers+=unsigned(fire(a))+unsigned(fire(b));
      check(fire(result)==(e==last+1),"registered output use");
      if (fire(result)) check(result.dat.read()==expected,"winner payload");
      wait();
    }
    check(attempts==((one || offer_a) ? 1u : 2u),"wrong number of decisions");
    check(violation.read()==(u.kind==cascade && !offer_a),"same-Horizon dependency");
    check(answer==expected && transfers==unsigned(expected!=0),"wrong delivery");
    std::cout << name() << " decisions=" << attempts << " winner=" << answer
              << " report edge=" << last+1 << " dependent same-edge B=" << violation.read() << "\n";
    checked=true;
  }

  void trace(sc_trace_file *tf) {
    const std::string p=std::string(name())+".";
    trace_bus(tf,a,p+"a"); trace_bus(tf,b,p+"b"); trace_bus(tf,result,p+"result");
    sc_trace(tf,u.poll_a,p+"poll_a"); sc_trace(tf,u.poll_b,p+"poll_b");
    sc_trace(tf,u.choose,p+"choose"); sc_trace(tf,violation,p+"violation");
  }
};

int sc_main(int argc,char **argv) {
  simulation sim(argc,argv);
  Top a("fast_b",cascade,false,1), b("reg_b",registered,false,1), c("arb_b",atomic_choice,false,1);
  Top d("fast_late",cascade,false,2), e("reg_late",registered,false,2), f("arb_late",atomic_choice,false,2);
  Top g("fast_both",cascade,true,1), h("reg_both",registered,true,1), i("arb_both",atomic_choice,true,1);
  Top j("fast_none",cascade,false,0), k("reg_none",registered,false,0), l("arb_none",atomic_choice,false,0);
  Top *trials[]={&a,&b,&c,&d,&e,&f,&g,&h,&i,&j,&k,&l};
  for (Top *t:trials) sim.bind(*t);
  sim.start(); sc_start(10,SC_NS);
  bool complete=true;
  for (Top *t:trials) complete=complete && t->checked;
  check(a.answer==c.answer && a.violation.read()!=c.violation.read(),"same pins, different decisions");
  check(d.answer!=e.answer && d.answer==f.answer,"late arrival exposes cadence");
  return sim.result(complete);
}
