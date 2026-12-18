#include "dut.h"
#include "../rules_common/sim.h"
#include <deque>
#include <vector>

struct Top : sc_module {
  sc_in<bool> SC_NAMED(clk), SC_NAMED(rst_bar);
  sc_signal<bool> SC_NAMED(window), SC_NAMED(pause);
  sc_signal<unsigned> SC_NAMED(error);
  msg_channel<word_t> SC_NAMED(put), SC_NAMED(get);
  sync_channel<> SC_NAMED(s);
  dut u;
  std::vector<unsigned> history;
  bool checked = false;

  SC_HAS_PROCESS(Top);
  Top(sc_module_name name,control c) : sc_module(name),u("u",c) {
    u.clk(clk); u.rst_bar(rst_bar); u.window(window); u.pause(pause);
    u.put(put); u.get(get); u.s(s);
#ifndef __SYNTHESIS__
    put.disable_spawn_out(); get.disable_spawn_in();
#endif
    SC_THREAD(owner); sensitive << clk.pos(); reset_signal_is(rst_bar,false);
    SC_THREAD(environment); sensitive << clk.pos(); reset_signal_is(rst_bar,false);
    SC_THREAD(peer); sensitive << clk.pos(); reset_signal_is(rst_bar,false);
    SC_THREAD(monitor); sensitive << clk.pos(); reset_signal_is(rst_bar,false);
  }

  void owner() {
    put.vld = false; put.dat = 0;
    wait();
    for (unsigned w : {17u,42u,73u}) {
      put.dat = w; put.vld = true;
      do { wait(); } while (!put.rdy.read());
      put.vld = false;
      if (w==42) while (!u.closed.read() && !(s.vld && s.rdy)) wait();
    }
  }

  void environment() {
    window = false; pause = false; get.rdy = false;
    wait();
    for (unsigned e=1; e<=9; ++e) {
      pause = e==3;
      window = e>=5;
      get.rdy = e==4 || e==7 || e==8;
      wait();
    }
  }

  void peer() {
    s.reset_push(); wait(); wait();
    s.sync_write();
  }

  void monitor() {
    wait(); wait();
    const bool suppressed = u.mode==close_early;
    unsigned fault = 0, push = 0, sync = 0;
    std::deque<unsigned> queue;
    for (unsigned e=1; e<=9; ++e) {
      const bool active = e>=2 && !sync;
      const bool current = u.now.read(), later = u.future.read();
      check(u.pending.read()==active, "incorrect sync reach interval");
      check(current==(u.sel_now.read() && !u.full_a.read()) &&
            later==(u.sel_next.read() && !u.full_b.read()) &&
            put.rdy.read()==(current || later), "actual mux equation");
      if (active && (!u.sel_now.read() || later) && !fault) fault = e;
      if (active) check(put.vld && put.dat.read()==42, "lost current owner");
      check(fire(put)==(e==1 || (!suppressed && (e==5 || e==6))), "admission edge");
      if (fire(put)) check(put.dat.read()==(e==1 ? 17 : e==5 ? 42 : 73), "wrong word");
      check(s.vld.read()==(e>=2 && e<=5) && s.rdy.read()==(e==5), "barrier offers");
      check(fire(get)==(e==4 || (!suppressed && (e==7 || e==8))), "drain edge");
      if (fire(get)) {
        check(!queue.empty() && get.dat.read()==queue.front(), "wrong old head");
        if (!queue.empty()) queue.pop_front();
      }
      if (fire(put)) {
        const unsigned word = put.dat.read().to_uint();
        queue.push_back(word);
        if (word==42) {
          check(current && !push, "wrong grant for q");
          push = e;
        }
        if (word==73) check(later && sync && sync<e, "next interval started too soon");
      }
      if (s.rdy && s.vld) {
        check(!sync, "duplicate barrier");
        sync = e;
        if (!push && !fault) fault = e;
      }
      // Pack observed transfers for the cross-trial comparison.
      history.push_back((fire(put) ? put.dat.read().to_uint() : 0) |
                        (fire(get) ? get.dat.read().to_uint()<<8 : 0) |
                        ((s.rdy && s.vld) ? 1u<<16 : 0));
      error = fault;
      wait(100,SC_PS);
      check(unsigned(u.full_a.read())+unsigned(u.full_b.read())==queue.size(), "bank balance");
      check(u.served.read()==bool(push) && u.closed.read()==bool(sync), "joint update");
      if (e==5) check(u.full_a.read()==!suppressed && !u.full_b.read(), "wrong bank after close");
      wait();
    }
    const unsigned expected = u.mode==correct ? 0 : u.mode==revoke_current ? 3 : 5;
    check(fault==expected && sync==5 && push==(suppressed ? 0u : 5u), "gate or fence verdict");
    check(queue.empty() && put.vld.read()==suppressed, "unexpected residue");
    std::cout << name() << "   current Push=" << push << " sync=" << sync
              << "   first invalid sample=" << fault << "\n";
    checked = true;
  }

  void trace(sc_trace_file *tf) {
    const std::string p = std::string(name())+".";
    trace_bus(tf,put,p+"put"); trace_bus(tf,get,p+"get");
    sc_trace(tf,s.vld,p+"vld"); sc_trace(tf,s.rdy,p+"rdy");
    sc_trace(tf,u.pending,p+"pending"); sc_trace(tf,u.closed,p+"closed");
    sc_trace(tf,u.full_a,p+"full_a"); sc_trace(tf,u.full_b,p+"full_b");
    sc_trace(tf,u.sel_now,p+"sel_now"); sc_trace(tf,u.sel_next,p+"sel_next");
    sc_trace(tf,u.now,p+"now"); sc_trace(tf,u.future,p+"future");
    sc_trace(tf,u.served,p+"served"); sc_trace(tf,error,p+"fault");
  }
};

int sc_main(int argc,char **argv) {
  simulation sim(argc,argv);
  Top a("correct",correct), b("revoked",revoke_current), c("leak",leak), d("early",close_early);
  sim.bind(a); sim.bind(b); sim.bind(c); sim.bind(d);
  sim.start(); sc_start(14,SC_NS);
  check(a.history==b.history && a.history==c.history && a.history!=d.history,
        "shared-ready transfer comparison");
  return sim.result(a.checked && b.checked && c.checked && d.checked);
}
