#include "dut.h"
#include "../rules_common/sim.h"
#include "order.h"

struct Top : sc_module {
  sc_in<bool> SC_NAMED(clk);
  sc_in<bool> SC_NAMED(rst_bar);
  msg_channel<word_t> SC_NAMED(admit);
  msg_channel<word_t> SC_NAMED(capture);
  msg_channel<word_t> SC_NAMED(retire);
  edge_fifo<2> SC_NAMED(q);
  dut SC_NAMED(stages);
  const bool stall;
  bool checked = false;

  SC_HAS_PROCESS(Top);
  Top(sc_module_name name, bool pause) : sc_module(name), stall(pause) {
    q.clk(clk); q.rst_bar(rst_bar); q.put(admit); q.get(capture);
    stages.clk(clk); stages.rst_bar(rst_bar);
    stages.capture(capture); stages.retire(retire);
#ifndef __SYNTHESIS__
    retire.disable_spawn_in();   // Control the actual process-facing Pop.
#endif
    SC_THREAD(producer);
    sensitive << clk.pos();
    reset_signal_is(rst_bar, false);
    SC_THREAD(consumer);
    sensitive << clk.pos();
    reset_signal_is(rst_bar, false);
    SC_THREAD(monitor);
    sensitive << clk.pos();
    reset_signal_is(rst_bar, false);
  }

  void producer() {
    admit.reset_push();
    wait();
    for (unsigned i=0; i<6; ++i) admit.push(i);
  }

  void consumer() {
    retire.rdy = false;
    wait();
    if (stall) wait(5);  // Withhold retirement until edge 6.
    retire.rdy = true;
  }

  void monitor() {
    wait();
    wait();
    History h;
    // Each column gives observed payloads in order. -1 denotes no action.
    for (int t=1; t<=12; ++t) {
      const int p = fire(admit) ? admit.dat.read().to_int() : -1;
      const int c = fire(capture) ? capture.dat.read().to_int() : -1;
      const int m = stages.move.read() ? stages.a.read().to_int() : -1;
      const int r = fire(retire) ? retire.dat.read().to_int() : -1;
      h.record(Admit,p,t); h.record(Capture,c,t);
      h.record(Move,m,t); h.record(Retire,r,t);
      h.verify_prefix();
      if (t == 4) {
        check(q.used.read()==1 && q.data[0].read()==2 && stages.a_valid &&
              stages.a.read()==1 && retire.vld && retire.dat.read()==0, "wrong old snapshot");
        if (!stall)
          check(p==3 && c==2 && m==1 && r==0, "wrong four-way replacement");
      }
      if (stall && (t==5 || t==6))
        check(q.used.read()==2 && admit.vld && admit.dat.read()==4 && p<0,
              "full ingress must refuse the offered 4 even during Capture");
      if (stall && t==6) check(c==2 && m==1 && r==0, "failed restart");
      if (stall && t==7) check(p==4, "missing admission following release");

      wait(100, SC_PS);
      const int a = stages.a_valid ? stages.a.read().to_int() : -1;
      const int b = retire.vld ? retire.dat.read().to_int() : -1;
      if (t == 4 && !stall)
        check(q.used.read()==1 && q.data[0].read()==3 && a==2 && b==1,
              "expected Q=[3], a=2, b=1 after replacement");
      check(q.used.read() == unsigned(h.count[Admit]-h.count[Capture]), "bad queue count");
      for (unsigned i=0; i<q.used.read(); ++i)
        check(q.data[i].read().to_uint() == h.count[Capture]+i, "wrong queued word");
      check(a == (h.count[Capture]>h.count[Move] ? h.count[Move] : -1), "wrong stage a");
      check(b == (h.count[Move]>h.count[Retire] ? h.count[Retire] : -1), "wrong stage b");
      if (t <= 7)
        std::cout << name() << " edge " << t << "  Admit/Capture/Move/Retire "
                  << p << "/" << c << "/" << m << "/" << r
                  << "  after: n=" << q.used << " a=" << a << " b=" << b << "\n";
      wait();
    }
    h.finish(stall);
    checked = true;
  }

  void trace(sc_trace_file *tf) {
    const std::string p = std::string(name()) + ".";
    trace_bus(tf, admit, p+"admit"); trace_bus(tf, capture, p+"capture");
    trace_bus(tf, retire, p+"retire");
    sc_trace(tf, q.used, p+"n"); sc_trace(tf, q.data[0], p+"head");
    sc_trace(tf, stages.a_valid, p+"a_valid"); sc_trace(tf, stages.a, p+"a");
    sc_trace(tf, stages.move, p+"move");
  }
};

int sc_main(int argc, char **argv) {
  simulation sim(argc, argv);
  Top flowing("flowing",false), paused("paused",true);
  sim.bind(flowing); sim.bind(paused);
  sim.start();
  sc_start(16, SC_NS);
  return sim.result(flowing.checked && paused.checked);
}
