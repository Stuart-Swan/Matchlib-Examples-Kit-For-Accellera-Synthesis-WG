#include "dut.h"
#include "../rules_common/sim.h"

struct Top : sc_module {
  sc_in<bool> SC_NAMED(clk);
  sc_in<bool> SC_NAMED(rst_bar);
  dut SC_NAMED(src);
  edge_fifo<> SC_NAMED(fifo);
  msg_channel<word_t> SC_NAMED(put);
  msg_channel<word_t> SC_NAMED(get);
  const int drain;
  bool checked = false;

  SC_HAS_PROCESS(Top);
  Top(sc_module_name name, int first_pop) : sc_module(name), drain(first_pop) {
    src.clk(clk); src.rst_bar(rst_bar); src.out1(put);
    fifo.clk(clk); fifo.rst_bar(rst_bar); fifo.put(put); fifo.get(get);
#ifndef __SYNTHESIS__
    get.disable_spawn_in();
#endif
    SC_THREAD(reader);
    sensitive << clk.pos();
    reset_signal_is(rst_bar, false);
    SC_THREAD(monitor);
    sensitive << clk.pos();
    reset_signal_is(rst_bar, false);
  }

  void reader() {
    get.rdy = false;
    wait();
    wait(drain-1);
    get.rdy = true;
  }

  void monitor() {
    wait();
    wait();
    const int release = drain+1;  // The Pop cannot release old-full space early.
    int start = 0, activations = 0, pushes = 0, pops = 0;
    unsigned prev_owner = 0, previous_prep = 0;
    for (int t=1; t<=release+4; ++t) {
      const unsigned owner = put.vld ? put.dat.read().to_uint() : 0;
      const bool entered = owner && owner!=prev_owner;
      const bool inherited = start!=0;
      const bool disabled = put.vld && !put.rdy;
      if (inherited) {
        check(owner==prev_owner && !entered, "new owner during inherited block");
        check(src.prepared.read()==previous_prep, "new call reached while restricted");
      }
      if (disabled && !inherited) { start = t; ++activations; }
      if (!disabled) start = 0;
      std::cout << name() << " edge " << t << "   owner=" << owner
                << "   prepared/returned=" << src.prepared << "/" << src.returned
                << "   L1 restricted=" << inherited << "   L2 start=" << start
                << "   Push/Pop=" << fire(put) << "/" << fire(get) << "\n";
      check(entered==(t==1 || t==2 || t==release+1), "wrong issue on the pins");
      check(owner==unsigned(t==1 ? 1 : t<=release ? 2 : t<=release+2 ? 3 : 0),
            "request disappeared, advanced early or changed data");
      check(inherited==((t>=3 && t<=release) || t==release+2), "wrong L1 window");
      check(start==((t>=2 && t<release) ? 2 : t==release+1 ? release+1 : 0),
            "incorrect activation lifetime");
      check(fire(put)==(t==1 || t==release || t==release+2), "wrong Push cycle");
      check(fire(get)==(t==drain || t==release+1 || t==release+3), "wrong Pop cycle");
      check(put.rdy.read()==(pushes==pops), "incorrect old-space test");
#ifdef __SYNTHESIS__
      check(src.returned.read()==unsigned(pushes), "serial call returned early");
      check(src.prepared.read()==unsigned(pushes<3 ? pushes+1 : 3), "serial preparation");
#else
      check(src.returned.read()==unsigned(pushes<3 ? pushes+1 : 3), "port return count");
      check(src.prepared.read()==unsigned(t==1 ? 2 : 3), "early call preparation");
#endif
      if (fire(put)) ++pushes;
      if (fire(get)) { ++pops; check(get.dat.read().to_int()==pops, "wrong FIFO order"); }
      prev_owner = owner;
      previous_prep = src.prepared.read();
      wait();
    }
    check(activations==2 && pushes==3 && pops==3, "incomplete activation trace");
    checked = true;
  }

  void trace(sc_trace_file *tf) {
    const std::string p = std::string(name())+".";
    trace_bus(tf,put,p+"put"); trace_bus(tf,get,p+"get");
    sc_trace(tf,src.prepared,p+"prepared"); sc_trace(tf,src.returned,p+"returned");
    sc_trace(tf,fifo.used,p+"used");
  }
};

int sc_main(int argc, char **argv) {
  simulation sim(argc,argv);
  Top guide("guide",3), longer("longer",5);
  sim.bind(guide); sim.bind(longer);
  sim.start();
  sc_start(13,SC_NS);
  return sim.result(guide.checked && longer.checked);
}
