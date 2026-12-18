#include "dut.h"
#include "../rules_common/sim.h"

enum pattern { changes, stable, restored };

struct Top : sc_module {
  sc_in<bool> SC_NAMED(clk), SC_NAMED(rst_bar);
  sc_signal<bool> SC_NAMED(go);
  sc_signal<word_t> SC_NAMED(i1), SC_NAMED(o1);
  msg_channel<word_t> SC_NAMED(operand);
  const pattern pins;
  dut u;
  bool checked=false;
  unsigned binding=0, observed=0, mismatch=0;

  SC_HAS_PROCESS(Top);
  Top(sc_module_name name,pattern p,bool early) : sc_module(name),pins(p),u("u",early) {
    u.clk(clk); u.rst_bar(rst_bar); u.go(go); u.i1(i1); u.o1(o1); u.pop1(operand);
    SC_THREAD(drive); sensitive << clk.pos(); reset_signal_is(rst_bar,false);
    SC_THREAD(send); sensitive << clk.pos(); reset_signal_is(rst_bar,false);
    SC_THREAD(monitor); sensitive << clk.pos(); reset_signal_is(rst_bar,false);
  }

  void drive() {
    go=false; i1=0; wait();
    i1=3; wait();
    go=true; i1=5; wait();
    go=false;
    if (pins!=stable) i1=8;
    wait();
    if (pins!=stable) i1=11;
    wait();
    i1=pins==changes ? 17 : 5;
  }

  void send() {
    operand.reset_push(); wait(); wait(4);
    operand.push(10);
  }

  void monitor() {
    wait(); wait();
    const unsigned access=u.early ? 2 : 5;
    const unsigned expected=(!u.early && pins==changes) ? 17 : 5;
    for (unsigned e=1; e<=8; ++e) {
      check(go.read()==(e==2), "go schedule");
      if (go.read()) binding=i1.read().to_uint();
      if (e==3 || e==4) check(i1.read()==(pins==stable ? 5u : 3*e-1), "intervening pin");
      check(fire(operand)==(e==5) && (e!=5 || operand.dat.read()==10), "Pop transfer");
      check(o1.read()==(e<6 ? 0 : expected+10), "output at sampling edge");
      if (e==6) observed=o1.read().to_uint();
      wait(100,SC_PS);
      check(u.popped.read()==(e>=5) && u.closed.read()==(e>=6), "call or closing wait");
      check(u.read_done.read()==(e>=access), "read placement");
      check(u.sampled.read()==(e>=access ? expected : 0), "sampled operand");
      if (e==access && u.sampled.read()!=binding) mismatch=e;
      wait();
    }
    check(binding==5 && mismatch==((!u.early && pins==changes) ? 5u : 0u),
          "unexpected anchor comparison");
    check((observed==binding+10)==(mismatch==0), "wrong anchored verdict");
    std::cout << name() << "   binding=" << binding << " Read at=" << access
              << " observed=" << observed << " first mismatch=" << mismatch << "\n";
    checked=true;
  }

  void trace(sc_trace_file *tf) {
    const std::string p=std::string(name())+".";
    trace_bus(tf,operand,p+"operand");
    sc_trace(tf,i1,p+"i1"); sc_trace(tf,go,p+"go"); sc_trace(tf,o1,p+"o1");
    sc_trace(tf,u.read_done,p+"read_done"); sc_trace(tf,u.sampled,p+"sampled");
    sc_trace(tf,u.popped,p+"popped"); sc_trace(tf,u.closed,p+"closed");
  }
};

int sc_main(int argc,char **argv) {
  simulation sim(argc,argv);
  Top a("raw",changes,false), b("rewrite",changes,true);
  Top c("held_raw",stable,false), d("held_rewrite",stable,true);
  Top e("back_raw",restored,false), f("back_rewrite",restored,true);
  Top* trials[]={&a,&b,&c,&d,&e,&f};
  for (auto t:trials) sim.bind(*t);
  sim.start(); sc_start(12,SC_NS);
  bool ok=true;
  for (auto t:trials) ok &= t->checked;
  return sim.result(ok);
}
