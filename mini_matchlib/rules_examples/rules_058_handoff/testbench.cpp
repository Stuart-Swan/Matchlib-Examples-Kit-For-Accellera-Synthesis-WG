#include "dut.h"
#include "../rules_common/sim.h"
#include <vector>

struct Top : sc_module {
  sc_in<bool> SC_NAMED(clk), SC_NAMED(rst_bar);
  msg_channel<word_t> SC_NAMED(link);
  sc_signal<unsigned> SC_NAMED(first_error);
  dut u;
  const bool early_ready;
  std::vector<unsigned> transfers;
  bool checked = false;

  SC_HAS_PROCESS(Top);
  Top(sc_module_name name,handoff h,bool accept=false)
    : sc_module(name),u("u",h),early_ready(accept) {
    u.clk(clk); u.rst_bar(rst_bar); u.out1(link);
#ifndef __SYNTHESIS__
    link.disable_spawn_in();
#endif
    SC_THREAD(sink); sensitive << clk.pos(); reset_signal_is(rst_bar,false);
    SC_THREAD(monitor); sensitive << clk.pos(); reset_signal_is(rst_bar,false);
  }

  void sink() {
    link.rdy = false;
    wait(); wait(2);
    link.rdy = true;
    wait();
    link.rdy = early_ready;
    wait();
    link.rdy = false;
    wait();
    link.rdy = true;
  }

  void monitor() {
    wait(); wait();
    const bool nb = u.next==poll;
    const unsigned second_issue = u.next==delayed || u.next==ownerless ? 5 : 4;
    unsigned live = 0, starts = 0, closed = 0, fault = 0;
    for (unsigned e=1; e<=8; ++e) {
      const bool transfer = fire(link);
      if (u.issue.read()) {
        check(!live, "replaced a pending owner");
        live = ++starts;
        if (live==2) check(closed && closed<e, "Issue did not follow the sync");
      }
      check(u.issue.read()==(e==1 || e==second_issue), "Issue attribution");
      check(u.owner.read()==live, "decode changed without Issue or retirement");
      if (link.vld.read() && !live && !fault) fault = e;
      if (live) check(link.vld.read() && link.dat.read()==37, "withdrawal or unstable word");
      if (transfer) {
        check(live!=0, "transfer has no caller");
        transfers.push_back(e);
      }
      check(u.release.read()==(e==3), "incorrect unary release");
      if (u.release.read()) {
        check(transfer && live==1, "sync without blocking predecessor");
        closed = e;
      }
      if (transfer || (nb && live==2)) live = 0;
      first_error = fault;
      wait(100,SC_PS);
      check(u.returned.read()==(e>=(nb ? 4u : 6u)), "second return time");
      check(u.hit.read()==(u.returned.read() && (!nb || early_ready)), "second result");
      wait();
    }
    std::vector<unsigned> expected{3};
    if (!nb || early_ready) expected.push_back(nb ? 4 : 6);
    check(transfers==expected && !live && starts==2, "wrong completed history");
    check(fault==(u.next==ownerless ? 4u : 0u), "ownerless interval verdict");
    std::cout << name() << "   sync=" << closed << "   second Issue=" << second_issue
              << "   transfers=" << transfers.size() << "   ownerless edge=" << fault << "\n";
    checked = true;
  }

  void trace(sc_trace_file *tf) {
    const std::string p = std::string(name())+".";
    trace_bus(tf,link,p+"link"); sc_trace(tf,u.owner,p+"owner"); sc_trace(tf,u.issue,p+"issue");
    sc_trace(tf,u.release,p+"release"); sc_trace(tf,u.returned,p+"returned");
    sc_trace(tf,u.hit,p+"hit"); sc_trace(tf,first_error,p+"first_error");
  }
};

int sc_main(int argc,char **argv) {
  simulation sim(argc,argv);
  Top a("adjacent",immediate), b("gap",delayed), c("bad",ownerless);
  Top d("miss",poll), f("hit",poll,true);
  sim.bind(a); sim.bind(b); sim.bind(c); sim.bind(d); sim.bind(f);
  sim.start(); sc_start(13,SC_NS);
  check(a.transfers==b.transfers && a.transfers==c.transfers, "control changed transfers");
  return sim.result(a.checked && b.checked && c.checked && d.checked && f.checked);
}
