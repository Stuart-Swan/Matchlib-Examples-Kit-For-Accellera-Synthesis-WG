#include "dut.h"
#include "../rules_common/triple_test.h"

void Top::inspect(int t) {
  const unsigned n = unsigned(d.v0)+unsigned(d.v1);
  const bool capture = fire(d.ha);
  check(capture==fire(d.hb) && capture==fire(d.hc), "partial joint acquisition");
  for (int i=0; i<3; ++i) check(acquired[i]==retired+n, "missing cache charge");
  if (d.v1) check(d.k1.read()==value(retired) && d.ta.dat.read()==d.k1.read()
                  && d.tb.dat.read()==d.k1.read() && d.tc.dat.read()==d.k1.read(),
                  "wrong terminal cache");
  if (d.v0) check(d.k0.read()==value(retired+unsigned(d.v1)), "wrong K0 owner");

  if (second_edge && (t==4 || t==5)) {
    const unsigned q = t==4 ? 1 : 0;
    check(d.qa.q.read()==q && d.qb.q.read()==q && d.qc.q.read()==q && q+n==2,
          "capture changed inventory");
    check(d.v1 && capture==(t==4) && d.v0.read()==(t==5), "wrong empty-slot capture");
    std::cout << name() << " before edge " << t << "   q=" << q
              << " N=" << n << " outstanding per input=" << q+n << "\n";
  }
  if (delay_index==1 && t==3)
    check(!d.hc.vld && d.ha.vld && d.hb.vld && !capture && d.move,
          "missing younger c obstructed older work");
  if (block_edge && t==4) {
    check(n==2 && d.qa.q.read()==1 && d.retire && d.move && capture,
          "missing simultaneous replacement");
    check(d.pa.vld && !d.pa.rdy && d.pb.vld && !d.pb.rdy && d.pc.vld && !d.pc.rdy,
          "current retirement released credit early");
  }
  if (block_edge && t==5)
    check(fire(d.pa) && fire(d.pb) && fire(d.pc) && !fire(d.result),
          "credit restoration or output hold");
}

void Top::trace_path(sc_trace_file *tf,const std::string& p) {
  sc_trace(tf,d.v0,p+"v0"); sc_trace(tf,d.v1,p+"v1");
  sc_trace(tf,d.k0,p+"k0"); sc_trace(tf,d.k1,p+"k1");
  sc_trace(tf,d.move,p+"move");
}

int sc_main(int argc,char **argv) {
  simulation sim(argc,argv);
  // Two admissions on edges 1 and 3. First batch prepared for edge 5.
  Top counts("counts",{5,7},3,-1,1,0,5,3);
  Top pressure("pressure",{4,7,9,11,13,15},3,-1,1,5);
  Top missing("missing",{4,10,12,14},3,1,7);
  sim.bind(counts); sim.bind(pressure); sim.bind(missing);
  for (unsigned a=0; a<256; ++a)
    for (unsigned b=0; b<256; ++b)
      for (unsigned c=0; c<256; ++c)
        if (dut::join(a,b,c)!=(a%16 + 16*(b%16) + 32*(c%16))%256)
          return sim.result(false);
  sim.start();
  sc_start(23,SC_NS);
  return sim.result(counts.checked && pressure.checked && missing.checked);
}
