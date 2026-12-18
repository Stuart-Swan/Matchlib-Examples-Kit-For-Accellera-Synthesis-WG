#include "dut.h"
#include "../rules_common/sim.h"

struct Top : sc_module {
  sc_in<bool> SC_NAMED(clk), SC_NAMED(rst_bar);
  sc_signal<bool> SC_NAMED(busy);
  sc_signal<unsigned> SC_NAMED(first_split), SC_NAMED(first_overbook);
  msg_channel<word_t> SC_NAMED(a), SC_NAMED(b), SC_NAMED(result);
  dut u;
  const unsigned index_b, release;
  unsigned answer=0;
  bool checked=false;

  SC_HAS_PROCESS(Top);
  Top(sc_module_name name,mode m,unsigned address=6,unsigned opens=1)
    : sc_module(name),u("u",m),index_b(address),release(opens) {
    u.clk(clk); u.rst_bar(rst_bar); u.a(a); u.b(b); u.result(result); u.busy0(busy);
    SC_THREAD(left); sensitive << clk.pos(); reset_signal_is(rst_bar,false);
    SC_THREAD(right); sensitive << clk.pos(); reset_signal_is(rst_bar,false);
    SC_THREAD(sink); sensitive << clk.pos(); reset_signal_is(rst_bar,false);
    SC_THREAD(monitor); sensitive << clk.pos(); reset_signal_is(rst_bar,false);
  }

  void left() { a.reset_push(); wait(); if (u.policy!=only_b) a.push(2); }
  void right() { b.reset_push(); wait(); if (u.policy!=only_a) b.push(index_b); }
  void sink() { result.reset_pop(); wait(); answer=result.pop().to_uint(); }

  void monitor() {
    busy=false; first_split=0; first_overbook=0;
    wait();
    const bool group=u.policy!=only_a && u.policy!=only_b;
    const bool split=u.policy==serialize_bad, over=u.policy==overbook_bad;
    const bool impossible=u.policy==paired && index_b==6;
    const unsigned ta=impossible || u.policy==only_b ? 0 : release;
    const unsigned tb=impossible || u.policy==only_a ? 0 : split ? 2 : release;
    const unsigned value=(ta ? 5 : 0)+(tb ? (index_b==6 ? 17 : 7) : 0);
    unsigned bad=0, excess=0, individual=0;
    for (unsigned e=1;e<=9;++e) {
      busy=(e<release);
      wait();
      const bool x=fire(a), y=fire(b);
      if (x!=y && group && !bad) bad=e;
      const unsigned uses0=unsigned(x)+unsigned(y && index_b==6);
      const unsigned ports=busy.read() ? 0 : u.policy==dual_port ? 2 : 1;
      if (uses0>ports && !excess) excess=e;
      first_split=bad; first_overbook=excess;
      if (u.eligible_a.read() && u.eligible_b.read()) ++individual;
      check(x==(e==ta) && y==(e==tb),"index acceptance");
      check(a.vld.read()==(u.policy!=only_b && (impossible || e<=ta)),"A persistence");
      check(b.vld.read()==(u.policy!=only_a && (impossible || e<=tb)),"B persistence");
      if (a.vld.read()) check(a.dat.read()==2,"A address");
      if (b.vld.read()) check(b.dat.read()==index_b,"B address");
      check(u.conflict.read()==(impossible || ((split || over) && e==1)),"port conflict");
      if (e<release) check(!u.eligible_a.read() && u.eligible_b.read(),"independent eligibility");
      check(fire(result)==(!impossible && e==std::max(ta,tb)+1),"result edge");
      if (fire(result)) check(result.dat.read()==value,"wrong lookup sum");
      wait(100,SC_PS);
      check(u.pending.read()==(impossible ? 3u : unsigned(e<ta)+2*unsigned(e<tb)),"remaining members");
    }
    check(individual==(impossible ? 9u : group ? 1u : 0u),"individual feasibility");
    check(excess==unsigned(over) && bad==unsigned(split) && answer==value,"resource and atomicity checks");
    std::cout << name() << " A=" << ta << " B=" << tb << " individually feasible="
              << individual << " first split=" << bad << " excess=" << excess << " sum=" << answer << "\n";
    checked=true;
  }

  void trace(sc_trace_file *tf) {
    const std::string p=std::string(name())+".";
    trace_bus(tf,a,p+"a"); trace_bus(tf,b,p+"b"); trace_bus(tf,result,p+"result");
    sc_trace(tf,busy,p+"busy"); sc_trace(tf,u.eligible_a,p+"eligible_a");
    sc_trace(tf,u.eligible_b,p+"eligible_b"); sc_trace(tf,u.conflict,p+"conflict");
    sc_trace(tf,u.pending,p+"pending"); sc_trace(tf,first_split,p+"split");
    sc_trace(tf,first_overbook,p+"overbook");
  }
};

int sc_main(int argc,char **argv) {
  simulation sim(argc,argv);
  Top a("left",only_a), b("right",only_b), c("conflict",paired), d("dual",dual_port),
      e("separate",paired,3), f("delayed",paired,3,4), g("split",serialize_bad), h("over",overbook_bad);
  Top *trials[]={&a,&b,&c,&d,&e,&f,&g,&h};
  for (Top *t:trials) sim.bind(*t);
  sim.start(); sc_start(14,SC_NS);
  bool complete=true;
  for (Top *t:trials) complete=complete && t->checked;
  check(d.answer==g.answer && h.answer==d.answer && d.answer==a.answer+b.answer,"same sum control");
  return sim.result(complete);
}
