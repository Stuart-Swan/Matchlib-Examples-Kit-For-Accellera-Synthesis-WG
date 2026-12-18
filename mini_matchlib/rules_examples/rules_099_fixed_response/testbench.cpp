#include "dut.h"
#include "../rules_common/sim.h"
#include <array>

struct Top : sc_module {
  sc_in<bool> SC_NAMED(clk), SC_NAMED(rst_bar);
  msg_channel<word_t> SC_NAMED(req), SC_NAMED(resp);
  sc_signal<bool> SC_NAMED(strobe), SC_NAMED(valid);
  sc_signal<word_t> SC_NAMED(address), SC_NAMED(data);
  dut u{"u"};
  const bool held, late;
  std::array<unsigned,3> issues{}, replies{}, bytes{};
  unsigned fault=0;
  bool checked=false;

  SC_HAS_PROCESS(Top);
  Top(sc_module_name name,bool stall,bool delayed)
      : sc_module(name),held(stall),late(delayed) {
    u.clk(clk); u.rst_bar(rst_bar); u.cmd(req); u.result(resp);
    u.strobe(strobe); u.address(address); u.valid(valid); u.data(data);
#ifndef __SYNTHESIS__
    resp.disable_spawn_in();
#endif
    SC_THREAD(driver); sensitive << clk.pos(); reset_signal_is(rst_bar,false);
    SC_THREAD(sink); sensitive << clk.pos(); reset_signal_is(rst_bar,false);
    SC_THREAD(device); sensitive << clk.pos(); reset_signal_is(rst_bar,false);
    SC_THREAD(monitor); sensitive << clk.pos(); reset_signal_is(rst_bar,false);
  }
  void driver() {
    req.reset_push(); wait();
    req.push(7); req.push(9); req.push(7);
  }
  void sink() {
    resp.rdy=false; wait();
    if (held) wait(7);
    resp.rdy=true;
  }
  void device() {
    valid=false; data=0; wait();
    for (unsigned j=0;j<3;++j) {
      do { wait(); } while (!strobe.read());
      const word_t a=address.read();
      wait();
      if (late && j==0) wait();             // Fault isolated to the first pulse
      data=a*3+1; valid=true;
      wait();
      valid=false; data=0;                  // Exactly one edge of data
    }
  }

  void monitor() {
    const unsigned d=held ? 3 : 0;
    const unsigned accepts[]={1,6+d,11+d}, releases[]={5+d,10+d,15+d};
    const unsigned commands[]={7,9,7}, answers[]={22,28,22};
    unsigned in=0, sent=0, launches=0, captures=0, due=0;
    wait(); wait();
    for (unsigned e=1;e<=21;++e) {
      check(fire(req)==(in<3 && accepts[in]==e), "command schedule");
      if (fire(req)) {
        check(in<3 && req.dat.read()==commands[in] && in==sent, "command or slot reuse");
        if (in<3) issues[in++]=e;
      }
      check(strobe.read()==(launches<3 && e==accepts[launches]+1), "bus launch");
      if (strobe.read()) {
        check(!due && launches<3 && address.read()==commands[launches], "bus address");
        due=e+2; ++launches;
      }
      if (!fault && valid.read()!=(due==e)) fault=e;
      if (valid.read()) {
        check(captures<3 && data.read()==answers[captures], "bus data");
        check(due && e==due+unsigned(late && captures==0), "pulse schedule");
        ++captures; due=0;
      }
      check(resp.vld.read()==(sent<captures-unsigned(valid.read())), "response lifetime");
      if (resp.vld.read()) check(sent<3 && resp.dat.read()==answers[sent], "lost stored reply");
      check(fire(resp)==(sent<3 && releases[sent]==e), "delivery schedule");
      if (fire(resp) && sent<3) {
        replies[sent]=e; bytes[sent]=resp.dat.read().to_uint(); ++sent;
      }
      wait();
    }
    check(in==3 && sent==3 && captures==3 && launches==3 && !due, "missing transaction");
    check(fault==(late ? 4u : 0u), "bus timing verdict");
    std::cout << name() << "   deliveries=" << replies[0] << "," << replies[1]
              << "," << replies[2] << " first bus fault=" << fault << "\n";
    checked=true;
  }
  void trace(sc_trace_file *tf) {
    const std::string p=std::string(name())+".";
    trace_bus(tf,req,p+"req"); trace_bus(tf,resp,p+"resp");
    sc_trace(tf,strobe,p+"strobe"); sc_trace(tf,address,p+"address");
    sc_trace(tf,valid,p+"valid"); sc_trace(tf,data,p+"data");
  }
};

int sc_main(int argc,char **argv) {
  simulation sim(argc,argv);
  Top a("flow",false,false), b("held",true,false), c("late",true,true);
  sim.bind(a); sim.bind(b); sim.bind(c); sim.start(); sc_start(26,SC_NS);
  check(a.bytes==b.bytes && b.bytes==c.bytes, "data disagreement");
  check(b.issues==c.issues && b.replies==c.replies && b.fault!=c.fault,
        "controls must match at message transfers only");
  return sim.result(a.checked && b.checked && c.checked);
}
