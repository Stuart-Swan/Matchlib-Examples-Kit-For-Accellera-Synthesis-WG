#include "dut.h"
#include "../rules_common/sim.h"

const unsigned x[] = {250,  1, 255, 14};
const unsigned y[] = {  9,  2,   3, 90};
const unsigned sum[] = {3, 3, 2, 104};

struct Top : sc_module {
  sc_in<bool> SC_NAMED(clk);
  sc_in<bool> SC_NAMED(rst_bar);
  msg_channel<word_t> SC_NAMED(in_a), SC_NAMED(in_b), SC_NAMED(result);
  msg_channel<word_t> SC_NAMED(ha), SC_NAMED(hb), SC_NAMED(a), SC_NAMED(b);
  edge_fifo<2> SC_NAMED(qa), SC_NAMED(qb);
  stages<1> SC_NAMED(sa), SC_NAMED(sb);
  dut SC_NAMED(join);
  const int stall;
  bool checked = false;

  SC_HAS_PROCESS(Top);
  Top(sc_module_name name,int delay) : sc_module(name), stall(delay) {
    qa.clk(clk); qa.rst_bar(rst_bar); qa.put(in_a); qa.get(ha);
    qb.clk(clk); qb.rst_bar(rst_bar); qb.put(in_b); qb.get(hb);
    sa.clk(clk); sa.rst_bar(rst_bar); sa.head(ha); sa.tail(a);
    sb.clk(clk); sb.rst_bar(rst_bar); sb.head(hb); sb.tail(b);
    join.clk(clk); join.rst_bar(rst_bar); join.a(a); join.b(b); join.out1(result);
#ifndef __SYNTHESIS__
    result.disable_spawn_in();
#endif
    SC_THREAD(send_a); sensitive << clk.pos(); reset_signal_is(rst_bar,false);
    SC_THREAD(send_b); sensitive << clk.pos(); reset_signal_is(rst_bar,false);
    SC_THREAD(consumer); sensitive << clk.pos(); reset_signal_is(rst_bar,false);
    SC_THREAD(monitor); sensitive << clk.pos(); reset_signal_is(rst_bar,false);
  }

  void send_a() { in_a.reset_push(); wait(); for (auto v : x) in_a.push(v); }
  void send_b() { in_b.reset_push(); wait(); for (auto v : y) in_b.push(v); }
  void consumer() {
    result.rdy = false;
    wait();
    if (stall) wait(3+stall);
    result.rdy = true;
  }

  void monitor() {
    wait();
    wait();
    int pa = 0, pb = 0, pairs = 0, pushes = 0;
    for (int t=1; t<=15; ++t) {
      const bool pop = fire(a), push = fire(result);
      check(pop==fire(b), "partial pair");
      check(join.full.read()==(pairs>pushes) && result.vld.read()==(pairs>pushes),
            "wrong U occupancy");
      check(join.reserved.read()==(pairs==pushes && pairs<4), "reservation lost or overlapped U");
      check(!join.full || !join.reserved, "reserved an occupied U");
      check(a.vld.read()==sa.full[0].read() && b.vld.read()==sb.full[0].read(),
            "stage validity");
      if (result.vld)
        check(pushes<4 && join.u.read()==sum[pushes] && result.dat.read()==sum[pushes],
              "wrong result or U overwritten during stall");
      check(pop==(t==3 || t==5+stall || t==7+stall || t==9+stall), "wrong retirement");
      check(push==(t==4+stall || t==6+stall || t==8+stall || t==10+stall), "wrong Push");
      if (pop) {
        check(pairs<pa && pairs<pb && pairs<4 && a.dat.read()==x[pairs] &&
              b.dat.read()==y[pairs], "wrong old logical returns");
        std::cout << name() << " edge " << t << "   pair " << pairs
                  << " = (" << a.dat << "," << b.dat << ")\n";
        ++pairs;
      }
      if (result.vld)
        std::cout << name() << " edge " << t << "   U=" << result.dat
                  << (push ? "   Push\n" : "   held\n");
      if (push) ++pushes;
      if (fire(in_a)) { check(pa<4 && in_a.dat.read()==x[pa], "bad admission a"); ++pa; }
      if (fire(in_b)) { check(pb<4 && in_b.dat.read()==y[pb], "bad admission b"); ++pb; }
      wait(100,SC_PS);
      check(qa.used.read()+unsigned(sa.full[0])==unsigned(pa-pairs) &&
            qb.used.read()+unsigned(sb.full[0])==unsigned(pb-pairs), "path inventory");
      if (pop) check(join.full && pairs<=4 && join.u.read()==sum[pairs-1], "wrong new U");
      wait();
    }
    check(pa==4 && pb==4 && pairs==4 && pushes==4, "incomplete stream");
    checked = true;
  }

  void trace(sc_trace_file *tf) {
    const std::string p = std::string(name())+".";
    trace_bus(tf,in_a,p+"in_a"); trace_bus(tf,in_b,p+"in_b");
    trace_bus(tf,a,p+"a"); trace_bus(tf,b,p+"b"); trace_bus(tf,result,p+"result");
    sc_trace(tf,join.reserved,p+"reserved"); sc_trace(tf,join.full,p+"full");
    sc_trace(tf,join.u,p+"u");
  }
};

int sc_main(int argc,char **argv) {
  simulation sim(argc,argv);
  Top flow("flow",0), held("held",3);
  sim.bind(flow); sim.bind(held);
  for (unsigned i=0; i<256; ++i)
    for (unsigned j=0; j<256; ++j)
      check(dut::combine(i,j)==(i+j)%256, "8-bit addition");
  sim.start();
  sc_start(19,SC_NS);
  return sim.result(flow.checked && held.checked);
}
