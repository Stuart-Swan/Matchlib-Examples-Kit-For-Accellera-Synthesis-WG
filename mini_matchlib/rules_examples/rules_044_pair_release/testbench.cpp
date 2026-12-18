#include "dut.h"
#include "../rules_common/sim.h"
#include "../rules_common/attempt.h"
#include <algorithm>

// Four actual units. Each bit in need[v] is a direct prerequisite.
// This checks a specific certificate inventory, separate from pin timing.
struct graph {
  enum unit { A0, A1, B0, G };
  unsigned need[4]={};

  void link(unit from,unit to) { need[to]|=1u<<from; }
  bool acyclic() const {
    unsigned order[]={0,1,2,3};
    do {
      unsigned seen=0;
      for (unsigned v:order) {
        if (need[v]&~seen) break;
        seen|=1u<<v;
      }
      if (seen==15) return true;
    } while (std::next_permutation(order,order+4));
    return false;
  }
  bool complete_group() const {
    const unsigned matches=(1u<<A0)|(1u<<B0);
    return (need[G]&matches)==matches;
  }
};

struct Top : sc_module {
  sc_in<bool> SC_NAMED(clk), SC_NAMED(rst_bar);
  msg_out<word_t> SC_NAMED(send_a), SC_NAMED(send_b);
  msg_channel<word_t> SC_NAMED(pa), SC_NAMED(pb), SC_NAMED(ha), SC_NAMED(hb);
  msg_channel<word_t> SC_NAMED(x), SC_NAMED(y);
  edge_fifo<1> SC_NAMED(qa), SC_NAMED(qb);
  dut path;
  const bool pinned;
  const int request;
  bool checked=false;

  SC_HAS_PROCESS(Top);
  Top(sc_module_name name,bool together,bool serial_pins,int issue)
    : sc_module(name),path("path",together),pinned(serial_pins),request(issue) {
#ifndef __SYNTHESIS__
    if (pinned) { send_a.enable_port_access(); send_b.enable_port_access(); }
    x.disable_spawn_in(); y.disable_spawn_in();
#endif
    send_a(pa); send_b(pb);
    qa.clk(clk); qa.rst_bar(rst_bar); qa.put(pa); qa.get(ha);
    qb.clk(clk); qb.rst_bar(rst_bar); qb.put(pb); qb.get(hb);
    path.clk(clk); path.rst_bar(rst_bar); path.a(ha); path.b(hb); path.x(x); path.y(y);
    SC_THREAD(producer);
    sensitive << clk.pos();
    reset_signal_is(rst_bar,false);
    SC_THREAD(consumer);
    sensitive << clk.pos();
    reset_signal_is(rst_bar,false);
    SC_THREAD(monitor);
    sensitive << clk.pos();
    reset_signal_is(rst_bar,false);
  }

  void producer() {
    if (pinned) {
      send_a.vld=false; send_a.dat=0; send_b.vld=false; send_b.dat=0;
    } else { send_a.reset_push(); send_b.reset_push(); }
    wait();
    if (pinned) {
      send_word(send_a,10,true);
      send_word(send_a,11,true);
      send_word(send_b,20,true);
    } else {
      send_a.push(10); send_a.push(11); send_b.push(20);
    }
  }

  void consumer() {
    x.rdy=false; y.rdy=false;
    wait();
    if (request>1) wait(request-1);
    x.rdy=true; y.rdy=true;       // Both requests precede terminal arrival.
    do { wait(); } while (!(x.vld && y.vld));
    x.rdy=false; y.rdy=false;
  }

  void certificate(int acquired,int a1,int b0,int g) {
    check(!path.coupled && acquired>=request && acquired<a1 && a1<b0 && b0<g,
          "missing serial witness or early acquisition");
    graph base;
    base.link(graph::A0,graph::A1); base.link(graph::A1,graph::B0);
    base.link(graph::A0,graph::G); base.link(graph::B0,graph::G);
    graph floor=base;
    floor.link(graph::G,graph::A1);
    check(!floor.acyclic(),"floor cycle missed");
    // This batch has no earlier placement operation. After eliminating
    // its release node, A0 is the only matching admission for the prefix.
    // Keep the release evidence distinct even though A0 already
    // precedes A1 in producer order. A missing support record can be
    // invisible to the graph after eliminating the auxiliary node.
    const unsigned support=acquired && acquired<a1 ? 1u<<graph::A0 : 0;
    check(support==(1u<<graph::A0) && request<=acquired,"missing release support");
    graph demand=base;
    demand.need[graph::A1]|=support;
    check(demand.complete_group() && demand.acyclic(),"demand support");
    graph over=demand; over.link(graph::B0,graph::A1);
    check(!over.acyclic(),"late sibling incorrectly required for release");
    graph under=demand; under.need[graph::G]&=~(1u<<graph::B0);
    check(under.acyclic() && !under.complete_group(),"missing group prerequisite");
    std::cout << name() << "  floor cyclic, demand acyclic, both bad graphs rejected\n";
  }

  void monitor() {
    wait(); wait();
#ifdef __SYNTHESIS__
    const bool eager=false;
#else
    const bool eager=!pinned;
#endif
    const bool stuck=path.coupled && !eager;
    const int take=stuck ? 0 : path.coupled ? 3 : std::max(2,request);
    const int second=take ? take+1 : 0;
    const int late=eager ? 2 : second ? second+1 : 0;
    const int join=stuck ? 0 : eager ? take+1 : late+1;
    const int end=join ? join+1 : 0;
    int a1=0,b0=0,g=0,acquired=0;
    for (int t=1; t<=11; ++t) {
      check(x.rdy.read()==(t>=request && (!end || t<=end)) && x.rdy.read()==y.rdy.read(),
            "batch issue or persistence");
      check(fire(pa)==(t==1 || t==second) && fire(pb)==(t==late),"producer order");
      if (fire(pa)) {
        check(pa.dat.read()==(t==1 ? 10 : 11),"a payload");
        if (t!=1) a1=t;
      }
      if (fire(pb)) { check(pb.dat.read()==20,"b payload"); b0=t; }
      if (t>=2 && (!second || t<=second))
        check(pa.vld && pa.dat.read()==11,"a1 request lost");
      check(fire(ha)==(t==take) && fire(hb)==(t==(path.coupled ? take : join)),
            "wrong acquisition");
      if (fire(ha)) { acquired=t; check(x.rdy && y.rdy && ha.dat.read()==10,"a0 identity"); }
      if (fire(hb)) check(hb.dat.read()==20,"b0 identity");
      check(path.join.read()==(t==join),"joint movement");
      check(fire(x)==fire(y) && fire(x)==(t==end),"partial or early atomic retirement");
      if (fire(x)) { g=t; check(x.dat.read()==10 && y.dat.read()==20,"pair values"); }
      if (stuck && t>=2) check(!pb.vld && !hb.vld && ha.vld && !ha.rdy,"lost coupled wait");
      wait(100,SC_PS);
      check(path.first.read()==(take && t>=take && t<join) &&
            path.last.read()==(join && t>=join && t<end),"slot owner");
      check(qa.used.read()+unsigned(path.first)+unsigned(path.last)==unsigned(1+bool(a1)-bool(g)),
            "a inventory");
      check(qb.used.read()+unsigned(path.first && path.coupled)+unsigned(path.last)==
            unsigned(bool(b0)-bool(g)),"b inventory");
      wait();
    }
    if (!stuck && !eager) certificate(acquired,a1,b0,g);
    std::cout << name() << "  first a=" << acquired << "  A1=" << a1 << "  B0=" << b0
              << "  G=" << g << " (0 absent)\n";
    checked=true;
  }

  void trace(sc_trace_file *tf) {
    const std::string p=std::string(name())+".";
    trace_bus(tf,pa,p+"pa"); trace_bus(tf,pb,p+"pb"); trace_bus(tf,ha,p+"ha");
    trace_bus(tf,hb,p+"hb"); trace_bus(tf,x,p+"x"); trace_bus(tf,y,p+"y");
    sc_trace(tf,path.first,p+"first"); sc_trace(tf,path.last,p+"last");
    sc_trace(tf,path.join,p+"join");
  }
};

int sc_main(int argc,char **argv) {
  simulation sim(argc,argv);
  Top a("staggered",false,true,1), b("late_demand",false,true,4);
  Top c("coupled",true,true,1), d("library_pair",false,false,1), e("library_joint",true,false,1);
  sim.bind(a); sim.bind(b); sim.bind(c); sim.bind(d); sim.bind(e);
  sim.start(); sc_start(15,SC_NS);
  return sim.result(a.checked && b.checked && c.checked && d.checked && e.checked);
}
