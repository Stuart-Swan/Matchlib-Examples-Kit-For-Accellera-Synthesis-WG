#include "dut.h"
#include "../rules_common/small_order.h"

// The four bits denote P0, P1, D0 and D1, respectively.
static const unsigned P0=1, P1=2, D0=4, D1=8;

template<unsigned Depth>
struct Top : sc_module {
  sc_in<bool> SC_NAMED(clk), SC_NAMED(rst_bar);
  msg_channel<word_t> SC_NAMED(put), SC_NAMED(get);
  edge_fifo<Depth> SC_NAMED(q);
  dut ends;
  bool checked=false;

  SC_HAS_PROCESS(Top);
  Top(sc_module_name name, int first) : sc_module(name), ends("ends",first) {
    q.clk(clk); q.rst_bar(rst_bar); q.put(put); q.get(get);
    ends.clk(clk); ends.rst_bar(rst_bar); ends.out(put); ends.in1(get);
    SC_THREAD(monitor);
    sensitive << clk.pos();
    reset_signal_is(rst_bar,false);
  }

  void monitor() {
    wait(); wait();
#ifdef __SYNTHESIS__
    const bool skid=false;
#else
    const bool skid=!ends.read_at;
#endif
    const int p1=Depth==1 ? 3 : 2;
    const int d0=ends.read_at ? ends.read_at : (skid ? 2 : 4);
    const int d1=Depth==1 ? 4 : (skid ? 4 : d0+1);
    int time[9]={};
    small_order history;
    unsigned fill=0;
    for (int t=1; t<=7; ++t) {
      check(q.used.read()==fill && put.rdy.read()==(fill<Depth) &&
            get.vld.read()==(fill!=0), "entry-state E4 test");
      check(put.vld.read()==(t<=p1), "lost Push");
      if (put.vld) check(put.dat.read()==(t==1 ? 0x61 : 0x62), "unstable Push");
      check(fire(put)==(t==1 || t==p1), "unexpected admission");
      check(fire(get)==(t==d0 || t==d1), "unexpected retirement");
      if (fire(put)) {
        const unsigned p=(history.vertices & P0) ? P1 : P0;
        history.commit(p); time[p]=t;
        ++fill;
      }
      if (fire(get)) {
        const unsigned d=(history.vertices & D0) ? D1 : D0;
        check(get.dat.read()==(d==D0 ? 0x61 : 0x62), "wrong old head");
        history.commit(d); time[d]=t;
        --fill;
      }
      if (t==2 && ends.read_at==3)
        check(history.vertices==(P0|P1) && fill==2, "lost two-admission prefix");
      wait(100,SC_PS);
      check(q.used.read()==fill, "occupancy update");
      const unsigned n=(t>=(skid ? 3 : d0))+(t>=d1);
      check(ends.returned.read()==n, "reader return timing");
      if (n) check(ends.value.read()==0x60+n, "reader value");
      wait();
    }
    check(history.vertices==15 && fill==0, "incomplete FIFO history");
    history.link(P0,P1); history.link(D0,D1);
    history.link(P0,D0); history.link(P1,D1);
    if (Depth==1) history.link(D0,P1);
    history.close();
    for (unsigned v=1; v<=8; v*=2)
      for (unsigned u=1; u<=8; u*=2)
        if (history.pred[v]&u) check(time[u]<time[v], "E4 order did not advance time");
    const auto cuts=history.ideals(15);
    const std::set<unsigned> chain={0,1,5,7,15}, diamond={0,1,3,5,7,15};
    check(cuts==(Depth==1 ? chain : diamond), "wrong FIFO ideals");
    // Compare the prerequisite for the second Push in two possible
    // completion witnesses. No changes to the operational FIFO or J graph.
    for (unsigned g=1; g<=Depth; ++g) {
      small_order witness=history;
      if (g==1) witness.link(D0,P1);
      witness.close();
      check(witness.ideals(15)==(g==1 ? chain : diamond), "wrong floor prerequisite");
      check(history.ideals(15)==cuts, "witness changed canonical order");
    }
    std::cout << name() << "  P=" << time[P0] << "," << time[P1]
              << "  D=" << time[D0] << "," << time[D1]
              << "  ideals=" << cuts.size() << "  P0,P1 alone=" << cuts.count(P0|P1)
              << "  g=1 requires D0 before P1\n";
    checked=true;
  }

  void trace(sc_trace_file *tf) {
    const std::string p=std::string(name())+".";
    trace_bus(tf,put,p+"put"); trace_bus(tf,get,p+"get");
    sc_trace(tf,q.used,p+"used"); sc_trace(tf,ends.returned,p+"returned");
    sc_trace(tf,ends.value,p+"value");
  }
};

int sc_main(int argc,char **argv) {
  simulation sim(argc,argv);
  Top<2> full("two_first",3), interior("interior",2), calls("library",0);
  Top<1> one("one_slot",2);
  sim.bind(full); sim.bind(interior); sim.bind(calls); sim.bind(one);
  sim.start(); sc_start(11,SC_NS);
  return sim.result(full.checked && interior.checked && calls.checked && one.checked);
}
