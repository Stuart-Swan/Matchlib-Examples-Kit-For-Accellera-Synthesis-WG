#include "dut.h"
#include "../rules_common/small_order.h"

const unsigned X=1, Y=2;
using Domain = std::set<unsigned>;

// Group identity is the endpoint ordinal. The monitor verifies its byte
// before using the bit representation. E4 fixes X before Y on this FIFO.
bool covers(const Domain& ideals,const Domain& domain) {
  for (unsigned h : domain) if (!ideals.count(h)) return false;
  return true;
}

bool no_y(const Domain& ideals) {
  for (unsigned h : ideals) if (h & Y) return false;
  return true;
}

struct Top : sc_module {
  sc_in<bool> SC_NAMED(clk), SC_NAMED(rst_bar);
  msg_channel<word_t> SC_NAMED(put), SC_NAMED(get);
  edge_fifo<2> q{"q"};
  dut u;
  sc_signal<unsigned> SC_NAMED(history);
  small_order order;
  Domain prefixes{0};
  const unsigned expected_y;
  bool checked = false;

  SC_HAS_PROCESS(Top);
  Top(sc_module_name name,unsigned gap,unsigned y_edge)
    : sc_module(name),u("u",gap),expected_y(y_edge) {
    q.clk(clk); q.rst_bar(rst_bar); q.put(put); q.get(get);
    u.clk(clk); u.rst_bar(rst_bar); u.put(put);
#ifndef __SYNTHESIS__
    get.disable_spawn_in();
#endif
    SC_THREAD(monitor); sensitive << clk.pos(); reset_signal_is(rst_bar,false);
  }

  void monitor() {
    get.rdy = false; history = 0;
    wait(); wait();
    for (unsigned e=1; e<=6; ++e) {
      check(!fire(get) && fire(put)==(e==1 || e==expected_y), "Push schedule");
      if (fire(put)) {
        const bool first = !order.vertices;
        check(put.dat.read()==(first ? 17 : 23), "wrong ordinal payload");
        order.commit(first ? X : Y);
        if (!first) { order.link(X,Y); order.close(); }
      }
      history = order.vertices;
      prefixes.insert(order.vertices);
      wait(100,SC_PS);
      const bool second = expected_y && e>=expected_y;
      check(q.used.read()==1+unsigned(second) && q.data[0].read()==17, "FIFO state");
      if (second) check(q.data[1].read()==23, "second FIFO slot");
      check(u.reached_y.read()!=second, "y reach or retirement");
      check(covers(order.ideals(X|Y),prefixes), "prefix failed to embed");
      wait();
    }
    checked = true;
  }

  void trace(sc_trace_file *tf) {
    const std::string p=std::string(name())+".";
    trace_bus(tf,put,p+"put"); trace_bus(tf,get,p+"get");
    sc_trace(tf,q.used,p+"used"); sc_trace(tf,history,p+"history");
    sc_trace(tf,u.reached_y,p+"reached_y");
  }
};

int sc_main(int argc,char **argv) {
  // A and D are fixed through edge 1, before inspecting either run.
  const Domain first_cycle{0,X};
  simulation sim(argc,argv);
  Top src("source",1,3), dst("target",2,4), stalled("deferred",12,0);
  sim.bind(src); sim.bind(dst); sim.bind(stalled); sim.start();
  sc_start(1750,SC_PS);                         // 7.25 ns, after edge 1
  const Domain short_ideals = src.order.ideals(X|Y);
  check(src.prefixes==first_cycle && dst.prefixes==first_cycle, "restricted exact coverage");
  check(short_ideals==first_cycle && no_y(short_ideals), "restricted property");
  check(src.u.reached_y.read() && !src.put.vld.read(), "y should be reached but unissued");
  sc_start(10,SC_NS);                           // Resume the very same carrier.
  const Domain longer = src.order.ideals(X|Y);
  check(longer==Domain{0,X,X|Y} && src.prefixes==longer, "ordered ideals");
  check(!covers(short_ideals,src.prefixes) && !no_y(longer), "expanded-domain rejection");
  check(covers(longer,dst.prefixes) && !longer.count(Y), "missing order or match");
  check(stalled.prefixes==first_cycle && !stalled.put.vld.read(), "finite deferral");
  std::cout << "First-cycle ideals=" << short_ideals.size() << " no y=" << no_y(short_ideals)
            << "   extended ideals=" << longer.size() << " no y=" << no_y(longer)
            << "   short covers extension=" << covers(short_ideals,src.prefixes) << "\n";
  return sim.result(src.checked && dst.checked && stalled.checked);
}
