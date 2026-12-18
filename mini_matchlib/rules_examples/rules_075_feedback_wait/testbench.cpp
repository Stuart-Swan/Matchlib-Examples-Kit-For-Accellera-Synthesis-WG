#include "dut.h"
#include "../rules_common/sim.h"

template<unsigned Depth>
struct Top : sc_module {
  sc_in<bool> SC_NAMED(clk), SC_NAMED(rst_bar);
  msg_channel<word_t> SC_NAMED(pa), SC_NAMED(pb), SC_NAMED(da), SC_NAMED(db), SC_NAMED(side);
  station a{"a",10}, b{"b",20};
  edge_fifo<Depth> ab{"ab"};
  edge_fifo<1> ba{"ba"};
  bool checked = false, accepted = false;

  SC_HAS_PROCESS(Top);
  explicit Top(sc_module_name name) : sc_module(name) {
    a.clk(clk); a.rst_bar(rst_bar); a.tx(pa); a.rx(db);
    b.clk(clk); b.rst_bar(rst_bar); b.tx(pb); b.rx(da);
    ab.clk(clk); ab.rst_bar(rst_bar); ab.put(pa); ab.get(da);
    ba.clk(clk); ba.rst_bar(rst_bar); ba.put(pb); ba.get(db);
    SC_THREAD(independent); sensitive << clk.pos(); reset_signal_is(rst_bar,false);
    SC_THREAD(accept); sensitive << clk.pos(); reset_signal_is(rst_bar,false);
    SC_THREAD(monitor); sensitive << clk.pos(); reset_signal_is(rst_bar,false);
  }

  void independent() {
    side.reset_push(); wait(); wait(2);
    side.push(77);
  }

  void accept() {
    side.reset_pop(); wait();
    check(side.pop()==77, "independent byte"); accepted = true;
  }

  void monitor() {
#ifdef __SYNTHESIS__
    const bool serial = true;
#else
    const bool serial = false;
#endif
    const bool stuck = serial && Depth==1;
    // Zero denotes an absent transfer, never an actual edge.
    const unsigned p2a = stuck ? 0 : Depth==2 ? 2 : 3;
    const unsigned p2b = stuck ? 0 : serial ? 4 : 3;
    const unsigned d1a = stuck ? 0 : serial ? 5 : 2;
    const unsigned d2a = stuck ? 0 : serial ? 6 : Depth==2 ? 3 : 4;
    const unsigned d1b = stuck ? 0 : serial ? 3 : 2;
    const unsigned d2b = stuck ? 0 : serial ? 5 : 4;
    unsigned ap=0, bp=0, ad=0, bd=0, closed=0;
    wait(); wait();
    for (unsigned e=1; e<=10; ++e) {
      check(pa.vld.read()==(ap<2) && pb.vld.read()==(bp<2), "missing or extra Push");
      if (ap<2) check(pa.dat.read()==10+ap, "A offer changed");
      if (bp<2) check(pb.dat.read()==20+bp, "B offer changed");
      check(fire(pa)==(e==1 || e==p2a) && fire(pb)==(e==1 || e==p2b), "Push timing");
      check(fire(da)==(e==d1a || e==d2a) && fire(db)==(e==d1b || e==d2b), "FIFO read timing");
      check(pa.rdy.read()==(ap-ad<Depth) && pb.rdy.read()==(bp-bd<1), "old capacity");
      check(da.vld.read()==(ap>ad) && db.vld.read()==(bp>bd), "old occupancy");
      if (da.vld.read()) check(da.dat.read()==10+ad, "A to B order");
      if (db.vld.read()) check(db.dat.read()==20+bd, "B to A order");
      if (pa.vld.read() && pb.vld.read() && !pa.rdy.read() && !pb.rdy.read() &&
          !da.rdy.read() && !db.rdy.read()) ++closed;
      ap += fire(pa); bp += fire(pb); ad += fire(da); bd += fire(db);
      check(fire(side)==(e==3), "independent transfer");
      wait(100,SC_PS);
      check(accepted==(e>=3), "unrelated workload acceptance");
      check(ab.used.read()==ap-ad && ba.used.read()==bp-bd, "feedback inventory");
      check(a.sent.read()==(serial ? ap : 2u) && b.sent.read()==(serial ? bp : 2u),
            "Push return versus pin transfer");
      check(a.reads.read()==bd && b.reads.read()==ad, "Pop returns");
      if (bd) check(a.first.read()==20, "A first word");
      if (ad) check(b.first.read()==10, "B first word");
      if (bd==2) check(a.second.read()==21, "A second word");
      if (ad==2) check(b.second.read()==11, "B second word");
      wait();
    }
    check(closed==(stuck ? 9u : 0u), "closed wait classification");
    check(ad+bd==(stuck ? 0u : 4u), "ring completion");
    std::cout << name() << "   second Pushes=" << p2a << "," << p2b
              << " closed samples=" << closed << " ring reads=" << ad+bd
              << " independent acceptance=3\n";
    checked = true;
  }

  void trace(sc_trace_file *tf) {
    const std::string p=std::string(name())+".";
    trace_bus(tf,pa,p+"pa"); trace_bus(tf,pb,p+"pb"); trace_bus(tf,side,p+"side");
    trace_bus(tf,da,p+"da"); trace_bus(tf,db,p+"db");
    sc_trace(tf,ab.used,p+"ab"); sc_trace(tf,ba.used,p+"ba");
    sc_trace(tf,a.sent,p+"asent"); sc_trace(tf,b.sent,p+"bsent");
    sc_trace(tf,a.reads,p+"areads"); sc_trace(tf,b.reads,p+"breads");
    sc_trace(tf,a.first,p+"a1"); sc_trace(tf,a.second,p+"a2");
    sc_trace(tf,b.first,p+"b1"); sc_trace(tf,b.second,p+"b2");
  }
};

int sc_main(int argc,char **argv) {
  simulation sim(argc,argv);
  Top<1> x("small");
  Top<2> y("extra");
  sim.bind(x); sim.bind(y); sim.start(); sc_start(16,SC_NS);
  return sim.result(x.checked && y.checked && x.accepted && y.accepted);
}
