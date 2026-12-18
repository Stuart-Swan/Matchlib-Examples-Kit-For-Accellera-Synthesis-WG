#include "dut.h"
#include "../rules_common/sim.h"

struct Top : sc_module {
  sc_in<bool> SC_NAMED(clk), SC_NAMED(rst_bar);
  msg_channel<word_t> SC_NAMED(token);
  sc_signal<bool> SC_NAMED(a), SC_NAMED(b), SC_NAMED(seen_a), SC_NAMED(service);
  sc_signal<unsigned> SC_NAMED(grant);
  dut SC_NAMED(arb);
  const int send_at;
  const bool inject;
  unsigned grants[2] = {};
  int illegal = 0;
  bool checked = false;

  SC_HAS_PROCESS(Top);
  Top(sc_module_name name,int edge,bool mask=false)
      : sc_module(name), send_at(edge), inject(mask) {
    arb.clk(clk); arb.rst_bar(rst_bar); arb.service(service);
    arb.irq_a(seen_a); arb.irq_b(b); arb.grant(grant);
    SC_THREAD(producer); sensitive << clk.pos(); reset_signal_is(rst_bar,false);
    SC_THREAD(adapter); sensitive << clk.pos(); reset_signal_is(rst_bar,false);
    SC_THREAD(other); sensitive << clk.pos(); reset_signal_is(rst_bar,false);
    SC_THREAD(opportunities); sensitive << clk.pos(); reset_signal_is(rst_bar,false);
    SC_METHOD(route);
    sensitive << a << service << arb.winner;
    SC_THREAD(monitor); sensitive << clk.pos(); reset_signal_is(rst_bar,false);
  }

  void producer() {
    token.reset_push(); wait();
    wait(send_at-1);
    token.push(0xa1);
  }

  void adapter() {
    token.reset_pop();
    a = false;
    wait();
    const word_t command = token.pop();
    a = command==0xa1;
    do { wait(); } while (grant.read()!=1);
    a = false;
  }

  void other() {
    b = false;
    wait();
    wait();
    b = true;
    do { wait(); } while (grant.read()!=2);
    b = false;
  }

  void opportunities() {
    service = false;
    wait();
    for (int t=1; t<=10; ++t) {
      service = t==4 || t==8;
      wait();
    }
  }

  void route() {
    // Fault control only. Hide an existing A at the first service sample.
    seen_a = a && !(inject && service && arb.winner.read()==0);
  }

  void monitor() {
    wait();
    wait();
    const unsigned first = send_at<4 && !inject ? 1 : 2;
    for (int t=1; t<=10; ++t) {
      check(fire(token)==(t==send_at), "wrong adapter message time");
      if (fire(token)) check(token.dat.read()==0xa1, "wrong request token");
      const bool serving = t==4 || t==8;
      check(service.read()==serving, "wrong service opportunity");
      check(a.read()==(t>send_at && t<=(first==1 ? 4 : 8)), "wrong A lifetime");
      check(b.read()==(t>=2 && t<=(first==2 ? 4 : 8)), "wrong B lifetime");
      if (seen_a.read()!=a.read() && !illegal) illegal = t;
      const unsigned actual = unsigned(a)+2*unsigned(b);
      const unsigned seen = unsigned(seen_a)+2*unsigned(b);
      const unsigned selected = grant.read();
      check(selected==(t==4 ? first : t==8 ? 3-first : 0), "wrong grant edge or priority");
      if (serving) {
        grants[t==4 ? 0 : 1] = selected;
        std::cout << name() << " edge " << t << "   requests A,B=" << a << "," << b
                  << "   sampled A,B=" << seen_a << "," << b
                  << "   grant=" << (selected==1 ? "A" : "B") << "\n";
        wait(100,SC_PS);
        check(arb.sampled.read()==seen && arb.winner.read()==selected, "bad decision record");
        if (!inject) check(arb.sampled.read()==actual, "request sample changed");
      }
      wait();
    }
    check(illegal==(inject ? 4 : 0), "unexpected request-path violation");
    checked = true;
  }

  void trace(sc_trace_file *tf) {
    const std::string p = std::string(name())+".";
    trace_bus(tf,token,p+"token");
    sc_trace(tf,a,p+"a"); sc_trace(tf,b,p+"b"); sc_trace(tf,seen_a,p+"seen_a");
    sc_trace(tf,service,p+"service"); sc_trace(tf,grant,p+"grant");
    sc_trace(tf,arb.sampled,p+"sampled"); sc_trace(tf,arb.winner,p+"winner");
  }
};

int sc_main(int argc,char **argv) {
  simulation sim(argc,argv);
  Top target("target",5), early("early",3), delayed("delayed",4), masked("masked",3,true);
  sim.bind(target); sim.bind(early); sim.bind(delayed); sim.bind(masked);
  sim.start();
  sc_start(14,SC_NS);
  check(early.grants[0]!=target.grants[0] && !early.illegal, "missing legal mismatch");
  check(delayed.grants[0]==target.grants[0] && !delayed.illegal, "missing legal match");
  check(masked.grants[0]==target.grants[0] && masked.illegal==4, "missing illegal match");
  std::cout << "First grant   early mismatch, delayed match, masked REJECT (expected)\n";
  return sim.result(target.checked && early.checked && delayed.checked && masked.checked);
}
