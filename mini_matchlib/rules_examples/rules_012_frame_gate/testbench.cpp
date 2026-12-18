#include "dut.h"
#include "../rules_common/sim.h"

enum stimulus { idle, requesting, shared };

struct Top : sc_module {
  sc_in<bool> SC_NAMED(clk);
  sc_in<bool> SC_NAMED(rst_bar);
  msg_channel<word_t> SC_NAMED(pixel);
  sync_channel<> SC_NAMED(frame);
  sc_signal<bool> SC_NAMED(select_next);
  dut SC_NAMED(gate);
  const stimulus kind;
  const int commit;
  bool checked = false;

  SC_HAS_PROCESS(Top);
  Top(sc_module_name name, stimulus which, int at)
      : sc_module(name), kind(which), commit(at) {
    gate.clk(clk); gate.rst_bar(rst_bar);
    gate.pixel(pixel); gate.frame(frame); gate.select_next(select_next);
    SC_THREAD(source);
    sensitive << clk.pos();
    reset_signal_is(rst_bar, false);
    SC_THREAD(peer);
    sensitive << clk.pos();
    reset_signal_is(rst_bar, false);
    SC_THREAD(monitor);
    sensitive << clk.pos();
    reset_signal_is(rst_bar, false);
  }

  void source() {
    pixel.reset_push();
    select_next = kind!=shared;
    wait();
    wait(3);
    if (kind==shared) {
      pixel.push(41);
#ifndef __SYNTHESIS__
      wait();   // Current bank is empty. Keep routing stable through edge 4.
#endif
      select_next = true;
    }
    if (kind==idle) wait(commit-3);
    pixel.push(73);
  }

  void peer() {
    frame.reset_push();
    wait();
    wait(commit-1);
    frame.sync_write();
  }

  void monitor() {
    wait();
    wait();
    int idle_violations = 0, next_count = 0, now_count = 0;
    for (int t=1; t<=commit+3; ++t) {
      const bool pending = t>=4 && t<=commit;
      const bool newer = select_next.read();
      const bool sync = frame.rdy && frame.vld;
      check(gate.reached.read()==(t>=4) && gate.opened.read()==(t>commit),
            "wrong reach or reopening edge");
      check(frame.rdy.read()==(t>=6 && t<=commit) && sync==(t==commit), "sync protocol");
      check(newer==(kind!=shared || t>4), "wrong bank selected");
      check(gate.now_term.read()==(!newer && !gate.now_full), "current leg disabled");
      check(gate.next_term.read()==(newer && t>commit && !gate.next_full), "next leg wrong");
      check(pixel.rdy.read()==(gate.now_term || gate.next_term), "wrong ready mux");
      check(!(gate.now_term && gate.next_term), "double allocation");
      if (pending && newer) {
        check(!gate.next_term && !gate.next_full, "future capacity exposed or consumed");
        check(pixel.vld.read()==(kind!=idle), "missing idle or requesting stimulus");
        if (pixel.vld) check(pixel.dat.read()==73, "unstable next pixel");
        // BF3 negative control. Replace the closed term with !valid on a
        // shadow port, leaving the actual circuit and stimulus untouched.
        const bool bad_ready = !pixel.vld;
        check((pixel.vld && bad_ready)==fire(pixel), "shadow transfer log changed");
        if (bad_ready) ++idle_violations;
      }
      check(fire(pixel)==((kind==shared && t==4) || t==commit+1), "unexpected admission");
      if (fire(pixel)) {
        if (newer) ++next_count;
        else ++now_count;
        check(pixel.dat.read()==(newer ? 73 : 41), "pixel went to wrong bank");
      }
      if (t>=4 && t<=commit+1)
        std::cout << name() << " edge " << t << "   V=" << pixel.vld
                  << "   R(now,next)=" << gate.now_term << "," << gate.next_term
                  << "   sync=" << sync << "   admit=" << fire(pixel) << "\n";
      wait(100,SC_PS);
      check(gate.now_full.read()==(kind==shared && t==4), "current word did not drain");
      check(gate.drained.read()==(kind==shared && t>=5 ? 41 : 0), "current word lost");
      check(gate.next_full.read()==(t>commit) && gate.next_word.read()==(t>commit ? 73 : 0),
            "wrong future bank state");
      wait();
    }
    check(next_count==1 && now_count==(kind==shared), "incorrect bank totals");
    check(idle_violations==(kind==idle ? commit-3 : 0), "idle fault escaped detection");
    if (idle_violations)
      std::cout << name() << "   REJECT !valid gate (expected), "
                << idle_violations << " idle violations, identical transfers\n";
    checked = true;
  }

  void trace(sc_trace_file *tf) {
    const std::string p = std::string(name())+".";
    trace_bus(tf,pixel,p+"pixel");
    sc_trace(tf,frame.rdy,p+"sync_ready"); sc_trace(tf,frame.vld,p+"sync_valid");
    sc_trace(tf,select_next,p+"select_next"); sc_trace(tf,gate.reached,p+"reached");
    sc_trace(tf,gate.opened,p+"opened"); sc_trace(tf,gate.now_term,p+"ready_now");
    sc_trace(tf,gate.next_term,p+"ready_next"); sc_trace(tf,gate.drained,p+"drained");
    sc_trace(tf,gate.next_full,p+"next_full"); sc_trace(tf,gate.next_word,p+"next_word");
  }
};

int sc_main(int argc, char **argv) {
  simulation sim(argc,argv);
  Top quiet("quiet",idle,6), busy("busy",requesting,6), mux("mux",shared,6),
      late("late",requesting,8);
  sim.bind(quiet); sim.bind(busy); sim.bind(mux); sim.bind(late);
  sim.start();
  sc_start(14,SC_NS);
  return sim.result(quiet.checked && busy.checked && mux.checked && late.checked);
}
