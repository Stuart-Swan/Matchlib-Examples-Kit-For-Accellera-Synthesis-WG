#include "dut.h"
#include "../rules_common/triple_test.h"

void Top::inspect(int t) {
  // Walk backwards from the terminal. A valid location owns the next
  // ordinal on every member acquired up to and including that position.
  unsigned j = retired;
  if (d.v2) {
    check(d.k2.read()==value(j) && d.ta.dat.read()==d.k2.read() &&
          d.tb.dat.read()==d.k2.read() && d.tc.dat.read()==d.k2.read(), "bad K2");
    ++j;
  }
  check(acquired[2]==j, "c ordinal or charge");
  if (d.v1) {
    check(d.k1.read()==raw(0,j)%16 + 16*(raw(1,j)%16), "bad K1");
    ++j;
  }
  check(acquired[1]==j, "b ordinal or charge");
  if (d.v0) {
    check(d.k0.read()==raw(0,j)%16, "bad K0");
    ++j;
  }
  check(acquired[0]==j, "a ordinal or charge");

  if (t==3) check(d.v0 && d.k0.read()==3, "first K0");
  if (t==4) check(d.v1 && d.k1.read()==83, "first K1");
  if (t==5) {
    check(d.v2 && d.k2.read()==51, "first K2");
    std::cout << name() << "   first cache sequence 3, 83, 51\n";
  }
  if (d.qa.cap && t==14) {
    check(retired==4 && d.v2 && d.v1 && d.v0 && d.retire, "missing groups 4,5,6");
    check(acquired[2]==5 && fire(d.hc) && acquired[1]==6 && fire(d.hb) &&
          !fire(d.ha), "incorrect simultaneous acquisitions");
    check(d.pa.vld && !d.pa.rdy && d.qa.q.read()==0, "old exclusive credit test");
    std::cout << name() << " edge 14   retire 4, acquire c[5] and b[6], no entry at 0\n";
  }
  if (d.qa.cap && t==15) {
    check(retired==5 && d.v2 && d.v1 && !d.v0 && d.hc.vld &&
          d.hc.dat.read()==words[2][6] && !d.ha.vld && !d.hb.vld,
          "wrong residue after replacement");
    check(fire(d.pa) && fire(d.pb), "released credit unavailable");
  }
  if (d.qa.cap && t==16)
    check(d.ha.vld && d.hb.vld && d.ha.dat.read()==words[0][7] &&
          d.hb.dat.read()==words[1][7], "wrong new heads");
  if (!d.qa.cap && retired==4 && d.retire) {
    check(t==(block_edge ? 14 : 13) && fire(d.ha) && fire(d.hb) && fire(d.hc)
          && d.ha.dat.read()==words[0][7], "missing full shift in uncapped trial");
    std::cout << name() << " edge " << t << "   retire 4, also enter a[7] at 0\n";
  }
}

void Top::trace_path(sc_trace_file *tf,const std::string& p) {
  sc_trace(tf,d.v0,p+"v0"); sc_trace(tf,d.v1,p+"v1"); sc_trace(tf,d.v2,p+"v2");
  sc_trace(tf,d.k0,p+"k0"); sc_trace(tf,d.k1,p+"k1"); sc_trace(tf,d.k2,p+"k2");
}

int sc_main(int argc,char **argv) {
  simulation sim(argc,argv);
  // Hold the fourth Push for one edge. This builds the example from empty.
  Top guide("guide",{5,7,9,11,14,16,18,20},3,-1,1,12);
  Top uncapped("uncapped",{5,7,9,11,13,15,17,19},0);
  Top same_pause("same_pause",{5,7,9,11,14,16,18,20},0,-1,1,12);
  sim.bind(guide); sim.bind(uncapped); sim.bind(same_pause);
  for (unsigned a=0; a<256; ++a)
    for (unsigned b=0; b<256; ++b) {
      const unsigned k = dut::add_b(dut::start(a),b);
      check(dut::start(a)==a%16 && k==(a%16)+16*(b%16), "partial function");
      for (unsigned c=0; c<256; ++c)
        if (dut::add_c(k,c)!=(a%16 + 16*(b%16) + 32*(c%16))%256)
          return sim.result(false);
    }
  sim.start();
  sc_start(28,SC_NS);
  return sim.result(guide.checked && uncapped.checked && same_pause.checked);
}
