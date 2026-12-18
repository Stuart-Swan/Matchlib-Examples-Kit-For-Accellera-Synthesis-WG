#include "dut.h"
#include "../rules_common/sim.h"

struct Top : sc_module {
  sc_in<bool> SC_NAMED(clk), SC_NAMED(rst_bar);
  sc_signal<word_t> SC_NAMED(input1);
  msg_channel<word_t> SC_NAMED(report);
  dut u;
  bool checked=false, received=false;
  unsigned byte=0;

  SC_HAS_PROCESS(Top);
  Top(sc_module_name name,write_case k) : sc_module(name),u("u",k) {
    u.clk(clk); u.rst_bar(rst_bar); u.input1(input1); u.report(report);
    SC_THREAD(driver); sensitive << clk.pos(); reset_signal_is(rst_bar,false);
    SC_THREAD(sink); sensitive << clk.pos(); reset_signal_is(rst_bar,false);
    SC_THREAD(monitor); sensitive << clk.pos(); reset_signal_is(rst_bar,false);
  }

  void driver() {
    input1=0; wait();
    input1=5; wait();
    input1=15; wait();
  }
  void sink() {
    report.reset_pop(); wait();
    byte=report.pop().to_uint(); received=true;
  }

  void monitor() {
    const unsigned at2=u.kind==delayed ? 0 : 15;
    const unsigned at3=u.kind==consecutive ? 25 : 15;
    unsigned first=0;
    wait(); wait();
    for (unsigned e=1;e<=6;++e) {
      const unsigned pin=u.output1.read().to_uint();
      check(input1.read()==(e==1 ? 5 : 15), "stimulus edge");
      check(pin==(e==1 ? 0 : e==2 ? at2 : at3), "pre-edge value");
      if (e==2 && pin!=15) first=e;
      check(u.derived.read()==(e<3 ? 0 : at2+1), "derived Write anchor");
      check(fire(report)==(e==4) && (e!=4 || report.dat.read()==at2), "report");
      wait(100,SC_PS);
      check(u.output1.read()==(e==1 ? at2 : at3), "after signal update");
      check(u.old_in_writer.read()==0, "writer saw its own pending update");
      check(u.captured.read()==(e<2 ? 0 : at2), "Read anchor");
      wait();
    }
    check(received && byte==at2 && first==(u.kind==delayed ? 2u : 0u), "edge-2 contract");
    std::cout << name() << "   sampled at 2=" << byte << " pin at 3=" << at3
              << " derived at 3=" << u.derived.read() << " first disagreement=" << first << "\n";
    checked=true;
  }

  void trace(sc_trace_file *tf) {
    const std::string p=std::string(name())+".";
    sc_trace(tf,input1,p+"input1"); sc_trace(tf,u.output1,p+"output1");
    sc_trace(tf,u.old_in_writer,p+"old"); sc_trace(tf,u.captured,p+"captured");
    sc_trace(tf,u.derived,p+"derived"); trace_bus(tf,report,p+"report");
  }
};

int sc_main(int argc,char **argv) {
  simulation sim(argc,argv);
  Top a("single",single), b("again",consecutive), c("late",delayed);
  sim.bind(a); sim.bind(b); sim.bind(c);
  sim.start(); sc_start(10,SC_NS);
  return sim.result(a.checked && b.checked && c.checked);
}
