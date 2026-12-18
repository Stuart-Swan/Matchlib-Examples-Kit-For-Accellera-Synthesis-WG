#include "dut.h"
#include "../rules_common/sim.h"

struct Top : sc_module {
  sc_in<bool> SC_NAMED(clk), SC_NAMED(rst_bar);
  msg_channel<word_t> SC_NAMED(put), SC_NAMED(get);
  sc_signal<unsigned> SC_NAMED(overdue), SC_NAMED(buffered);
  edge_fifo<> q{"q"};
  dut u;
  bool checked = false;

  SC_HAS_PROCESS(Top);
  Top(sc_module_name name,unsigned first,bool library=false)
    : sc_module(name),u("u",first,library) {
    q.clk(clk); q.rst_bar(rst_bar); q.put(put); q.get(get);
    u.clk(clk); u.rst_bar(rst_bar); u.tx(put); u.rx(get);
    SC_THREAD(monitor); sensitive << clk.pos(); reset_signal_is(rst_bar,false);
  }

  void monitor() {
#ifdef __SYNTHESIS__
    const bool skid = false;
#else
    const bool skid = u.library;
#endif
    const unsigned first = u.first;
    const unsigned d1 = skid ? 2 : first;
    const unsigned d2 = !first ? 0 : skid ? first+1 : first+3;
    const unsigned second = d1 ? d1+1 : 0;
    unsigned sent=0, moved=0, consumed=0, age=0, missed=0;
    overdue = 0; buffered = 0;
    wait(); wait();
    for (unsigned e=1; e<=11; ++e) {
      const bool waiting = sent>consumed;
      check(fire(put)==(e==1 || e==second), "wrong input transfer");
      if (e>=2 && sent<2) check(put.vld.read() && put.dat.read()==42, "lost blocked Push");
      if (fire(put)) ++sent;
      check(fire(get)==(e==d1 || e==d2), "wrong physical delivery");
      if (fire(get)) {
        check(get.dat.read()==(moved ? 42 : 17), "FIFO order");
        ++moved;
      }
      wait(100,SC_PS);
      const unsigned expected = first ? unsigned(e>=first)+unsigned(e>=first+3) : 0;
      check(u.calls.read()==expected && u.reads.read()==expected, "driver schedule or result");
      if (u.reads.read()!=consumed) {
        check(waiting && u.data.read()==(consumed ? 42 : 17), "driver received wrong word");
        ++consumed;
        age = 0;
      } else if (waiting && ++age==3 && !missed) missed = e;
      overdue = missed;
      check(sent>=moved && moved>=consumed && moved-consumed<=unsigned(skid), "lost word");
      check(q.used.read()==sent-moved, "physical FIFO accounting");
      buffered = moved-consumed;
      wait();
    }
    check(missed==(first==4 ? 0u : 4u), "three-edge consumer service promise");
    check(sent==(second ? 2u : 1u) && consumed==(first ? 2u : 0u), "prefix totals");
    std::cout << name() << "   physical reads=" << d1 << "," << d2
              << " second Push=" << second << " calls=" << consumed
              << " first missed deadline=" << missed << "\n";
    checked = true;
  }

  void trace(sc_trace_file *tf) {
    const std::string p=std::string(name())+".";
    trace_bus(tf,put,p+"put"); trace_bus(tf,get,p+"get");
    sc_trace(tf,q.used,p+"used"); sc_trace(tf,u.calls,p+"calls");
    sc_trace(tf,u.reads,p+"reads"); sc_trace(tf,u.data,p+"data");
    sc_trace(tf,buffered,p+"buffered"); sc_trace(tf,overdue,p+"overdue");
  }
};

int sc_main(int argc,char **argv) {
  simulation sim(argc,argv);
  Top a("timely",4), b("late",6), c("absent",0), d("poll",6,true), f("idle",0,true);
  sim.bind(a); sim.bind(b); sim.bind(c); sim.bind(d); sim.bind(f);
  sim.start(); sc_start(16,SC_NS);
  return sim.result(a.checked && b.checked && c.checked && d.checked && f.checked);
}
