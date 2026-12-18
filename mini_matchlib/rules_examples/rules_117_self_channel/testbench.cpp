#include "dut.h"
#include "../rules_common/sim.h"

template<unsigned depth>
struct Top : sc_module {
  sc_in<bool> SC_NAMED(clk), SC_NAMED(rst_bar);
  msg_channel<word_t> SC_NAMED(put), SC_NAMED(get);
  edge_fifo<depth> fifo{"fifo"};
  dut u;
  sc_signal<unsigned> SC_NAMED(missing);
  bool checked=false;

  SC_HAS_PROCESS(Top);
  Top(sc_module_name name,plan p) : sc_module(name),u("u",p) {
    fifo.clk(clk); fifo.rst_bar(rst_bar); fifo.put(put); fifo.get(get);
    u.clk(clk); u.rst_bar(rst_bar); u.tx(put); u.rx(get);
    SC_THREAD(monitor); sensitive << clk.pos(); reset_signal_is(rst_bar,false);
  }

  void monitor() {
    missing=0; wait(); wait();
#ifdef __SYNTHESIS__
    const bool prefetch=false;
#else
    const bool prefetch=u.schedule==calls;
#endif
    const bool ordered=u.schedule==serial_pins || (u.schedule==calls && !prefetch);
    const bool stuck=ordered && depth==1, faulty=u.schedule==lose_pop;
    const unsigned push2=stuck ? 0 : depth==1 ? 3 : 2;
    const unsigned pop1=stuck ? 0 : ordered ? 3 : 2;
    const unsigned pop2=stuck ? 0 : push2==3 || ordered ? 4 : 3;
    unsigned sends=0, takes=0, bad=0;
    for (unsigned e=1;e<=9;++e) {
      check(fire(put)==(e==1 || e==push2) && fire(get)==(e==pop1 || e==pop2),"endpoint schedule");
      check(put.rdy.read()==(sends-takes<depth) && get.vld.read()==(sends>takes),"old FIFO state");
      if (fire(put)) { check(put.dat.read()==(sends ? 34 : 17),"admission"); ++sends; }
      if (fire(get)) { check(get.dat.read()==(takes ? 34 : 17),"old head"); ++takes; }
      if (stuck && e>1) check(put.vld.read() && !get.rdy.read(),"self wait");
      wait(100,SC_PS);
      check(fifo.used.read()==sends-takes,"queue balance");
      if (u.reads.read()!=takes && !bad) bad=e;
      missing=bad;
      if (!prefetch) check(u.writes.read()==sends,"Push attribution");
      wait();
    }
    check(bad==(faulty ? 2u : 0u),"same-owner return lost");
    check(sends==(stuck ? 1u : 2u) && takes==(stuck ? 0u : 2u),"physical totals");
    check(u.first.read()==(stuck ? 0 : faulty ? 34 : 17) &&
          u.second.read()==(stuck || faulty ? 0 : 34),"per-direction delivery");
    std::cout << name() << " Push2=" << push2 << " Pop edges=" << pop1 << "," << pop2
              << " first missing return=" << bad << "\n";
    checked=true;
  }

  void trace(sc_trace_file *tf) {
    const std::string p=std::string(name())+".";
    trace_bus(tf,put,p+"put"); trace_bus(tf,get,p+"get");
    sc_trace(tf,fifo.used,p+"used"); sc_trace(tf,u.writes,p+"writes"); sc_trace(tf,u.reads,p+"reads");
    sc_trace(tf,u.first,p+"first"); sc_trace(tf,u.second,p+"second"); sc_trace(tf,missing,p+"missing");
  }
};

int sc_main(int argc,char **argv) {
  simulation sim(argc,argv);
  Top<1> a("serial1",serial_pins), b("overlap1",overlap), c("native1",calls);
  Top<2> d("serial2",serial_pins), e("overlap2",overlap), f("native2",calls), g("lost",lose_pop);
  sim.bind(a); sim.bind(b); sim.bind(c); sim.bind(d); sim.bind(e); sim.bind(f); sim.bind(g);
  sim.start(); sc_start(14,SC_NS);
  return sim.result(a.checked && b.checked && c.checked && d.checked && e.checked && f.checked && g.checked);
}
