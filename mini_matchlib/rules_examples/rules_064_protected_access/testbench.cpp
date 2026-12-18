#include "dut.h"
#include "../rules_common/sim.h"

struct Top : sc_module {
  sc_in<bool> SC_NAMED(clk), SC_NAMED(rst_bar);
  sc_signal<bool> SC_NAMED(service);
  sc_signal<unsigned> SC_NAMED(fault);
  msg_channel<word_t> SC_NAMED(q);
  sync_channel<> SC_NAMED(s);
  dut u;
  bool checked = false;
  unsigned admission = 0, completion = 0;

  SC_HAS_PROCESS(Top);
  Top(sc_module_name name,behavior b,bool early=false) : sc_module(name),u("u",b,early) {
    u.clk(clk); u.rst_bar(rst_bar); u.q(q); u.s(s);
#ifndef __SYNTHESIS__
    q.disable_spawn_in();
#endif
    SC_METHOD(route); sensitive << service << u.allocated;
    SC_THREAD(resource); sensitive << clk.pos(); reset_signal_is(rst_bar,false);
    SC_THREAD(peer); sensitive << clk.pos(); reset_signal_is(rst_bar,false);
    SC_THREAD(monitor); sensitive << clk.pos(); reset_signal_is(rst_bar,false);
  }

  void route() { q.rdy = service.read() && u.allocated.read(); }

  void resource() {
    service = false;
    wait(); wait(4);
    service = true;
  }

  // The peer executes its sync only after consuming the word. Thus
  // an early valid offer cannot authorize a premature sync handshake.
  void peer() {
    s.reset_pop();
    wait();
    do { wait(); } while (!fire(q));
    check(q.dat.read()==58, "wrong word");
    s.sync_read();
  }

  void monitor() {
    wait(); wait();
    unsigned error = 0, issue = 0;
    const bool lost = u.mode==drop_on_reach || u.mode==drop_on_offer;
    for (unsigned e=1; e<=9; ++e) {
      const bool reached = u.reached_q.read();
      if (u.reached_s.read() && !reached && !error) error = e;
      if (reached && !admission && !u.allocated.read() && !error) error = e;
      if (q.vld.read() && !issue) issue = e;
      if (issue && !admission) check(q.vld.read() && q.dat.read()==58, "request withdrawn");
      check(u.prepared.read()==(e>=2), "wrong preparation marker");
      check(s.vld.read()==(e>=3 && !completion), "sync offer not retained");
      check(q.rdy.read()==(service.read() && u.allocated.read()), "wrong resource grant");
      if (fire(q)) {
        check(issue && !admission && e==5, "unexpected or repeated admission");
        admission = e;
      }
      if (s.rdy && s.vld) {
        check(admission && admission<e && !completion, "sync fence failed");
        completion = e;
      }
      fault = error;
      wait(100,SC_PS);
      check(u.retired.read()==bool(admission) && u.closed.read()==bool(completion),
            "state does not reflect transfers");
      wait();
    }
    check(issue==(u.issue_early ? 2u : 4u), "wrong first request");
    check(admission==(lost ? 0u : 5u) && completion==(lost ? 0u : 6u), "completion pair");
    const unsigned expected = u.mode==premature_marker ? 1 : u.mode==drop_on_reach ? 2 :
                              u.mode==drop_on_offer ? 3 : 0;
    check(error==expected, "reach or allocation verdict");
    if (lost) check(q.vld && s.vld && service && !q.rdy && !s.rdy, "missing stalled suffix");
    std::cout << name() << "   Issue=" << issue << "   q=" << admission << " s=" << completion
              << "   first fault=" << error << "\n";
    checked = true;
  }

  void trace(sc_trace_file *tf) {
    const std::string p = std::string(name())+".";
    trace_bus(tf,q,p+"q"); sc_trace(tf,service,p+"service");
    sc_trace(tf,u.reached_q,p+"reach_q"); sc_trace(tf,u.reached_s,p+"reach_s");
    sc_trace(tf,u.prepared,p+"prepared"); sc_trace(tf,u.allocated,p+"allocated");
    sc_trace(tf,s.vld,p+"vld"); sc_trace(tf,s.rdy,p+"rdy");
    sc_trace(tf,u.retired,p+"retired"); sc_trace(tf,u.closed,p+"closed"); sc_trace(tf,fault,p+"fault");
  }
};

int sc_main(int argc,char **argv) {
  simulation sim(argc,argv);
  Top a("delay",preserve), b("issued",preserve,true), c("reach_loss",drop_on_reach);
  Top d("offer_loss",drop_on_offer), e("issued_loss",drop_on_offer,true);
  Top f("marker",premature_marker);
  Top *trials[] = {&a,&b,&c,&d,&e,&f};
  for (auto t:trials) sim.bind(*t);
  sim.start(); sc_start(13,SC_NS);
  bool all = true;
  for (auto t:trials) all = all && t->checked;
  return sim.result(all);
}
