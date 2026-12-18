#include "dut.h"
#include "../rules_common/sim.h"
#include <vector>

enum ending { complete, open_cut, cancel };

struct Top : sc_module {
  sc_in<bool> SC_NAMED(clk), SC_NAMED(rst_bar);
  sc_signal<bool> SC_NAMED(local_bar), SC_NAMED(enable);
  sc_signal<bool> SC_NAMED(clear);
  sc_signal<unsigned> SC_NAMED(bad);
  msg_channel<word_t> SC_NAMED(put), SC_NAMED(get), SC_NAMED(next);
  edge_fifo<1> fifo{"fifo"};
  dut u;
  const ending end;
  bool checked = false;
  std::vector<unsigned> messages;  // Observe target transfers only, hiding s.
  unsigned issue = 0, sync = 0, push = 0, delivery = 0;

  SC_HAS_PROCESS(Top);
  Top(sc_module_name name,bool prior,ending how,unsigned inject=0)
    : sc_module(name),u("u",prior,inject),end(how) {
    fifo.clk(clk); fifo.rst_bar(local_bar); fifo.put(put); fifo.get(get);
    u.clk(clk); u.rst_bar(local_bar); u.enable(enable); u.put(put); u.next(next);
#ifndef __SYNTHESIS__
    get.disable_spawn_in(); next.disable_spawn_in();
#endif
    SC_METHOD(reset_scope); sensitive << rst_bar << clear;
    SC_THREAD(environment); sensitive << clk.pos(); reset_signal_is(rst_bar,false);
    SC_THREAD(monitor); sensitive << clk.pos(); reset_signal_is(rst_bar,false);
  }

  void reset_scope() { local_bar = rst_bar.read() && !clear.read(); }

  void environment() {
    clear = false; enable = false; get.rdy = false; next.rdy = false;
    wait();
    for (unsigned e=1; e<=10; ++e) {
      clear = end==cancel && e>=5;
      enable = end==complete && e>=6;
      get.rdy = end==complete && (e==5 || e==8);
      next.rdy = end==complete && e>=9;
      wait();
    }
  }

  void monitor() {
    wait(); wait();
    unsigned fault = 0;
    const bool finish = end==complete;
    for (unsigned e=1; e<=10; ++e) {
      const bool active = local_bar.read();
      check(active==!(end==cancel && e>=5), "reset priority");
      // At reset entry, the old pending bit is visible until the update.
      const bool old_pending = e>=2 && (!finish || e<=6) && (end!=cancel || e<=5);
      check(u.pending.read()==old_pending, "sync lifetime");
      const bool request = active && u.has_q && (!finish || e<=6);
      check(put.vld.read()==request, "lost a pending Push");
      if (request) check(put.dat.read()==(e==1 ? 17 : 42), "unstable predecessor");
      check(fire(put)==(u.has_q && (e==1 || (finish && e==6))), "old-space check");
      if (fire(put) && e>1) {
        push = e;
        messages.push_back(put.dat.read().to_uint());
      }
      if (fire(get)) {
        check(get.dat.read()==(e==5 ? 17 : 42), "FIFO order");
        if (get.dat.read()==42) delivery = e;
      }
      check(fire(get)==(u.has_q && finish && (e==5 || e==8)), "delivery edge");
      // The preceding blocking transfer may complete on this same edge.
      if (u.release.read()) {
        check(!sync && (!u.has_q || (push && push<=e)), "sync without its predecessor");
        sync = e;
      }
      // The following interval uses a strict inequality, even if s is hidden.
      if (next.vld.read() && !issue) {
        issue = e;
        if (!sync || sync>=e) fault = e;
      }
      bad = fault;
      check(next.vld.read()==(finish && e>=(u.inject ? u.inject : 7) && e<=9),
            "successor lifetime");
      check(fire(next)==(finish && e==9), "successor transfer");
      if (next.vld.read()) check(next.dat.read()==73, "successor payload");
      if (fire(next)) messages.push_back(next.dat.read().to_uint());
      wait(100,SC_PS);
      check(u.closed.read()==(finish && e>=6), "wrong closing edge");
      if (!active) check(!fifo.used.read() && !u.pending.read(), "reset did not cancel");
      wait();
    }
    check(sync==(finish ? 6u : 0u) && push==(u.has_q ? sync : 0u), "invented completion");
    check(delivery==(finish && u.has_q ? 8u : 0u), "delivery timestamp");
    check(issue==(finish ? (u.inject ? u.inject : 7u) : 0u) && fault==u.inject,
          "following-Issue verdict");
    std::cout << name() << "   Push=" << push << " sync=" << sync << " next Issue=" << issue
              << " delivery=" << delivery << "   E5 fault=" << fault << "\n";
    checked = true;
  }

  void trace(sc_trace_file *tf) {
    const std::string p = std::string(name())+".";
    trace_bus(tf,put,p+"put"); trace_bus(tf,get,p+"get"); trace_bus(tf,next,p+"next");
    sc_trace(tf,local_bar,p+"local_bar"); sc_trace(tf,fifo.used,p+"used");
    sc_trace(tf,u.pending,p+"pending"); sc_trace(tf,u.release,p+"release");
    sc_trace(tf,u.closed,p+"closed"); sc_trace(tf,bad,p+"bad");
  }
};

int sc_main(int argc,char **argv) {
  simulation sim(argc,argv);
  Top a("joint",true,complete), b("early",true,complete,5), c("tie",true,complete,6);
  Top d("empty",false,complete), e("empty_early",false,complete,5), f("empty_tie",false,complete,6);
  Top g("pending",true,open_cut), h("reset",true,cancel);
  Top *trials[] = {&a,&b,&c,&d,&e,&f,&g,&h};
  for (auto t:trials) sim.bind(*t);
  sim.start(); sc_start(15,SC_NS);
  bool all = true;
  for (auto t:trials) all = all && t->checked;
  check(a.messages==std::vector<unsigned>({42,73}) && a.messages==b.messages &&
        b.messages==c.messages, "hidden sync changed the target messages");
  check(d.messages==std::vector<unsigned>({73}) && d.messages==e.messages &&
        e.messages==f.messages, "empty-interval projection");
  check(g.messages.empty() && h.messages.empty(), "invented pending transfer");
  return sim.result(all);
}
