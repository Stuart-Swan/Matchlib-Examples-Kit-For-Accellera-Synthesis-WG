#include "dut.h"
#include "../rules_common/sim.h"

struct Top : sc_module {
  sc_in<bool> SC_NAMED(clk);
  sc_in<bool> SC_NAMED(rst_bar);
  sc_signal<word_t> SC_NAMED(v);
  sc_signal<word_t> SC_NAMED(cfg);
  dut pair;
  const unsigned input;
  bool checked = false;

  SC_HAS_PROCESS(Top);
  Top(sc_module_name name, unsigned first, int stall, int lag)
      : sc_module(name), pair("pair",stall,lag), input(first) {
    pair.clk(clk); pair.rst_bar(rst_bar);
    pair.v(v); pair.cfg(cfg);
    SC_THREAD(change_input);
    sensitive << clk.pos();
    reset_signal_is(rst_bar, false);
    SC_METHOD(config_pins);
    sensitive << rst_bar << pair.g.rdy << pair.g.vld;
    SC_THREAD(monitor);
    sensitive << clk.pos();
    reset_signal_is(rst_bar, false);
  }

  void change_input() {
    v = input;
    wait();
    wait();
    v = 50;  // After P's first sample.
  }

  void config_pins() {
    // External environment. Offer 7 with valid once ready authorizes the
    // change. Hold this value thereafter, including the next unary wait.
    if (!rst_bar) cfg = 3;
    else if (pair.g.rdy && pair.g.vld) cfg = 7;
  }

  void monitor() {
    wait();
    wait();
    const int transfer = 2+pair.message_stall;
    const int sync = transfer+1+pair.sync_stall;
    const unsigned y = (input+3)%256;
    check(y!=99 && y!=53, "test data must distinguish old, live and captured values");
    int messages = 0, syncs = 0;
    for (int t=1; t<=sync+2; ++t) {
      const bool g = pair.g.rdy && pair.g.vld;
      check(v.read()==(t==1 ? input : 50u), "ordinary input stimulus");
      check(cfg.read()==(t<sync ? 3 : 7), "premature or missing update");
      check(pair.c.vld.read()==(t>=2 && t<=transfer) &&
            pair.c.rdy.read()==(t==transfer), "rendezvous request lost");
      if (pair.c.vld) check(pair.c.dat.read()==y, "stalled payload changed");
      if (fire(pair.c)) ++messages;
      check(pair.g.rdy.read()==(t>transfer && t<=sync), "sync offer not retained");
      check(g==(t==sync), "wrong g cycle");
      if (g) { ++syncs; check(messages==1, "g without its predecessor"); }
      check(pair.retained.read()==(t<=sync ? 99u : y), "retention before sample");
      check(pair.link.read()==(t<sync ? 99u : y), "wrong settled link");
      std::cout << name() << " edge " << t << "   v=" << v << " cfg=" << cfg
                << "   c=" << fire(pair.c) << " g=" << g << " h=" << (t==sync+1)
                << "   pending/retained/link=" << pair.pending << "/"
                << pair.retained << "/" << pair.link << "\n";
      wait(100,SC_PS);
      check(pair.a.read()==input && pair.k.read()==3 && pair.pending.read()==y,
            "initial sample or last-write fold");
      check(pair.initial_read.read()==99, "wrong initial value of link");
      check(pair.message.read()==(t>=transfer ? y : 0u), "wrong returned message");
      check(pair.retained.read()==(t>=sync ? y : 99u), "wrong retained update");
      check(pair.new_cfg.read()==(t>=sync ? 7 : 0), "P did not read new cfg at g");
      check(pair.at_g.read()==(t>=sync ? y : 0u), "Q did not read final Write at g");
      check(pair.at_h.read()==(t>sync ? y : 0u) && pair.finished.read()==(t>sync),
            "Q did not retain the value through h");
      wait();
    }
    check(messages==1 && syncs==1, "wrong transaction count");
    checked = true;
  }

  void trace(sc_trace_file *tf) {
    const std::string p = std::string(name())+".";
    trace_bus(tf,pair.c,p+"c");
    sc_trace(tf,v,p+"v"); sc_trace(tf,cfg,p+"cfg");
    sc_trace(tf,pair.g.rdy,p+"ready_g"); sc_trace(tf,pair.g.vld,p+"valid_g");
    sc_trace(tf,pair.a,p+"a"); sc_trace(tf,pair.k,p+"k");
    sc_trace(tf,pair.pending,p+"pending"); sc_trace(tf,pair.retained,p+"retained");
    sc_trace(tf,pair.link,p+"link"); sc_trace(tf,pair.new_cfg,p+"new_cfg");
    sc_trace(tf,pair.initial_read,p+"initial_read"); sc_trace(tf,pair.message,p+"message");
    sc_trace(tf,pair.at_g,p+"at_g"); sc_trace(tf,pair.at_h,p+"at_h");
    sc_trace(tf,pair.finished,p+"finished");
  }
};

int sc_main(int argc, char **argv) {
  simulation sim(argc,argv);
  Top fast("fast",5,0,0), stalled("stalled",5,3,2), wrap("wrap",254,2,1);
  sim.bind(fast); sim.bind(stalled); sim.bind(wrap);
  sim.start();
  sc_start(13,SC_NS);
  return sim.result(fast.checked && stalled.checked && wrap.checked);
}
