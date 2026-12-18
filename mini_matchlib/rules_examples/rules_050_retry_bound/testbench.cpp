#include "dut.h"
#include "../rules_common/sim.h"
#include <algorithm>

// Count just the failed-decision contribution to B4. The full count
// also includes the other executed epsilon steps of the caller.
struct stretches {
  const bool select_wait, hide_outer;
  unsigned current = 0, peak = 0, misses = 0, proof = 0, outer = 0;
  stretches(bool select, bool hide) : select_wait(select), hide_outer(hide) {}

  void decision(bool hit) {
    if (hit) { current = 0; return; } // A selected successful Pop.
    ++misses;
    peak = std::max(peak,++current);
  }
  void release() {
    if (!select_wait) return;
    current = 0;
    ++proof;
    if (!hide_outer) ++outer;
  }
};

struct Top : sc_module {
  sc_in<bool> SC_NAMED(clk), SC_NAMED(rst_bar);
  msg_channel<word_t> SC_NAMED(empty), SC_NAMED(peer);
  sc_signal<unsigned> SC_NAMED(selected), SC_NAMED(omitted), SC_NAMED(projected);
  sc_signal<unsigned> SC_NAMED(count);
  dut u{"u"};
  unsigned received = 0;
  bool checked = false;

  SC_CTOR(Top) {
    u.clk(clk); u.rst_bar(rst_bar); u.in1(empty); u.heartbeat(peer);
#ifndef __SYNTHESIS__
    empty.disable_spawn_out();
#endif
    empty.vld = false; empty.dat = 0;
    SC_THREAD(sink); sensitive << clk.pos(); reset_signal_is(rst_bar,false);
    SC_THREAD(monitor); sensitive << clk.pos(); reset_signal_is(rst_bar,false);
  }

  void sink() {
    peer.reset_pop();
    wait();
    for (unsigned i=1; i<=3; ++i) {
      const word_t v = peer.pop();
      check(v==i, "peer payload changed");
      ++received;
    }
  }

  void monitor() {
    wait(); wait();
    stretches kept(true,false), hidden(false,false), erased(true,true);
    unsigned last_release = 0;
    for (unsigned e=1; e<=8; ++e) {
      const unsigned id = u.owner.read();
      check(id==e && id==last_release+1 && u.closed.read()==last_release,
            "issue crossed its previous unary wait");
      check(empty.rdy && !empty.vld && u.decided.read()==e-1, "wrong active attempt");
      const bool transfer = fire(peer);
      check(transfer==(e==2 || e==5 || e==8), "peer activity misplaced");
      const bool accepted = fire(empty);
      wait(100,SC_PS);
      check(u.decided.read()==id && u.hit.read()==accepted && !accepted,
            "lost or successful decision on empty input");
      check(u.closed.read()==id && u.owner.read()==id+1, "wrong release or next owner");
      for (auto s : {&kept,&hidden,&erased}) {
        if (u.decided.read()==id) s->decision(u.hit.read());
        if (u.closed.read()==id) s->release();
        check(s->misses==e, "attribution changed across bindings");
      }
      last_release = u.closed.read();
      count = kept.misses;
      selected = kept.peak; omitted = hidden.peak; projected = erased.peak;
      check(kept.current==0 && kept.peak==1 && erased.current==0 && erased.peak==1,
            "lost a selected wait after projection");
      check(hidden.current==e && hidden.peak==e, "peer or clock restarted the stretch");
      check(kept.proof==e && kept.outer==e && erased.proof==e && erased.outer==0 &&
            hidden.proof==0 && hidden.outer==0, "wrong wait inventories");
      std::cout << "edge " << e << "   peer=" << transfer
                << "   peak failures selected/omitted/projected="
                << kept.peak << "/" << hidden.peak << "/" << erased.peak << "\n";
      wait();
    }
    check(received==3 && !fire(peer), "peer transfer count");
    checked = true;
  }

  void trace(sc_trace_file *tf) {
    const std::string p = std::string(name())+".";
    trace_bus(tf,empty,p+"empty"); trace_bus(tf,peer,p+"peer");
    sc_trace(tf,u.owner,p+"owner"); sc_trace(tf,u.decided,p+"decided");
    sc_trace(tf,u.closed,p+"closed"); sc_trace(tf,u.hit,p+"hit");
    sc_trace(tf,count,p+"count"); sc_trace(tf,selected,p+"selected");
    sc_trace(tf,omitted,p+"omitted"); sc_trace(tf,projected,p+"projected");
  }
};

int sc_main(int argc,char **argv) {
  simulation sim(argc,argv);
  Top trial("trial");
  sim.bind(trial); sim.start(); sc_start(12,SC_NS);
  return sim.result(trial.checked);
}
