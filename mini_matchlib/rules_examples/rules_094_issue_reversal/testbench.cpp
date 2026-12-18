#include "dut.h"
#include "../rules_common/sim.h"

enum scenario { original, reversed_q, crossed_overlap, crossed_library };

struct Top : sc_module {
  sc_in<bool> SC_NAMED(clk), SC_NAMED(rst_bar);
  msg_channel<word_t> SC_NAMED(a), SC_NAMED(b);
  endpoint p,q;
  const scenario which;
  bool checked=false;

  SC_HAS_PROCESS(Top);
  Top(sc_module_name name,scenario s)
      : sc_module(name),
        p("p",s==crossed_library ? native_calls : s==crossed_overlap ? overlap : send_first,17),
        q("q",s==crossed_library ? native_calls : s==crossed_overlap ? overlap :
              s==reversed_q ? send_first : receive_first,42),which(s) {
    p.clk(clk); p.rst_bar(rst_bar); p.tx(a); p.rx(b);
    q.clk(clk); q.rst_bar(rst_bar); q.tx(b); q.rx(a);
    SC_THREAD(monitor); sensitive << clk.pos(); reset_signal_is(rst_bar,false);
  }

  void monitor() {
    wait(); wait();
    bool blocked=which==reversed_q;
#ifdef __SYNTHESIS__
    blocked|=which==crossed_library;
#endif
    const unsigned last=blocked ? 0 : which==original ? 2 : 1;
    unsigned first_bad=0, sent_a=0, sent_b=0;
    bool q_pop_issued=false;
    for (unsigned e=1;e<=10;++e) {
      // In the first two cases Q's specified order is Pop A, then Push B.
      // An input ready is a request here only on the explicit pin variants.
      if (which==original || which==reversed_q) {
        q_pop_issued|=a.rdy.read();
        if (b.vld.read() && !q_pop_issued && !first_bad) first_bad=e;
      }
      if (blocked) {
        check(a.vld.read() && b.vld.read() && !a.rdy.read() && !b.rdy.read(),
              "closed wait changed");
      } else if (which==original) {
        check(a.vld.read()==(e==1) && a.rdy.read()==(e==1) &&
              b.vld.read()==(e==2) && b.rdy.read()==(e==2), "serial requests");
      }
      if (a.vld.read()) check(a.dat.read()==17, "A offer changed");
      if (b.vld.read()) check(b.dat.read()==42, "B offer changed");
      check(fire(a)==(!blocked && e==1) && fire(b)==(!blocked && e==last),
            "rendezvous timing");
      sent_a+=fire(a); sent_b+=fire(b);
      wait(100,SC_PS);
      check(p.done.read()==(!blocked && e>=last) && q.done.read()==p.done.read(), "completion");
      check(p.value.read()==(sent_b ? 42 : 0) && q.value.read()==(sent_a ? 17 : 0),
            "return data");
      wait();
    }
    check(first_bad==(which==reversed_q ? 1u : 0u), "missing earlier Issue");
    check(sent_a==unsigned(!blocked) && sent_b==sent_a, "transfer count");
    std::cout << name() << "   first reversal=" << first_bad
              << " transfers=" << sent_a+sent_b << " last=" << last << "\n";
    checked=true;
  }

  void trace(sc_trace_file *tf) {
    const std::string s=std::string(name())+".";
    trace_bus(tf,a,s+"a"); trace_bus(tf,b,s+"b");
    sc_trace(tf,p.done,s+"p_done"); sc_trace(tf,q.done,s+"q_done");
    sc_trace(tf,p.value,s+"p_value"); sc_trace(tf,q.value,s+"q_value");
  }
};

int sc_main(int argc,char **argv) {
  simulation sim(argc,argv);
  Top a("ordered",original), b("reversed",reversed_q);
  Top c("overlap",crossed_overlap), d("library",crossed_library);
  sim.bind(a); sim.bind(b); sim.bind(c); sim.bind(d);
  sim.start(); sc_start(14,SC_NS);
  return sim.result(a.checked && b.checked && c.checked && d.checked);
}
