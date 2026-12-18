#include "dut.h"
#include "../rules_common/triple_test.h"

// Walk downstream to upstream. Every live physical position, including
// one that is stalled, must represent the next unretired logical owner.
template<int M>
void path_check(const Top& top,const stages<M,true>& path,unsigned i) {
  unsigned j = top.retired;
  for (int k=M-1; k>=0; --k) {
    if (!path.full[k]) continue;
    check(path.data[k].read()==top.raw(i,j)%16, "bad per-position representation");
    ++j;
  }
  check(j==top.acquired[i], "lost staged owner");
}

void Top::inspect(int t) {
  path_check(*this,d.sa,0); path_check(*this,d.sb,1); path_check(*this,d.sc,2);
  if (t==3) check(d.ta.vld && !d.tb.vld && !d.tc.vld, "wrong first path delay");
  if (t==4) check(d.ta.vld && d.tb.vld && !d.tc.vld, "wrong second path delay");
  if (d.retire) {
    check(d.ta.dat.read()==raw(0,retired)%16 && d.tb.dat.read()==raw(1,retired)%16
          && d.tc.dat.read()==raw(2,retired)%16, "wrong terminal representations");
    std::cout << name() << "   physical=(" << d.ta.dat << "," << d.tb.dat
              << "," << d.tc.dat << ")\n";
  }
}

void Top::trace_path(sc_trace_file *tf,const std::string& p) {
  sc_trace(tf,d.sb.data[0],p+"b0");
  sc_trace(tf,d.sc.data[0],p+"c0"); sc_trace(tf,d.sc.data[1],p+"c1");
}

int sc_main(int argc,char **argv) {
  simulation sim(argc,argv);
  Top flow("flow",{5,7,9,11},0), late("late",{8,10,12,14},0,0,4);
  sim.bind(flow); sim.bind(late);
  for (unsigned i=0; i<256; ++i)
    check(stages<1,true>::transform(i)==i%16 && stages<2,true>::transform(i)==i%16 &&
          stages<3,true>::transform(i)==i%16, "low nibble");
  for (unsigned a=0; a<16; ++a)
    for (unsigned b=0; b<16; ++b)
      for (unsigned c=0; c<16; ++c)
        check(terminal::combine(a,b,c)==(a+16*b+32*c)%256, "terminal equation");
  sim.start();
  sc_start(22,SC_NS);
  return sim.result(flow.checked && late.checked);
}
