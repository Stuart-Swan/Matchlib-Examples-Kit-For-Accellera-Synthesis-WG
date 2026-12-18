#include "dut.h"
#include "../rules_common/sim.h"

template<unsigned F>
struct Top : sc_module {
  sc_in<bool> SC_NAMED(clk);
  sc_in<bool> SC_NAMED(rst_bar);
  msg_channel<word_t> SC_NAMED(put_a), SC_NAMED(put_b), SC_NAMED(ha), SC_NAMED(hb);
  msg_channel<word_t> SC_NAMED(a), SC_NAMED(b);
  msg_channel<pair_t> SC_NAMED(out1);
  edge_fifo<F> SC_NAMED(qa), SC_NAMED(qb);
  stages<2> SC_NAMED(sa), SC_NAMED(sb);
  dut SC_NAMED(join);
  const bool pause;
  bool checked = false;

  SC_HAS_PROCESS(Top);
  Top(sc_module_name name,bool hold) : sc_module(name), pause(hold) {
    qa.clk(clk); qa.rst_bar(rst_bar); qa.put(put_a); qa.get(ha);
    qb.clk(clk); qb.rst_bar(rst_bar); qb.put(put_b); qb.get(hb);
    sa.clk(clk); sa.rst_bar(rst_bar); sa.head(ha); sa.tail(a);
    sb.clk(clk); sb.rst_bar(rst_bar); sb.head(hb); sb.tail(b);
    join.clk(clk); join.rst_bar(rst_bar); join.a(a); join.b(b); join.out1(out1);
#ifndef __SYNTHESIS__
    out1.disable_spawn_in();     // The sink must impose the exact ready schedule.
#endif
    SC_THREAD(send_a); sensitive << clk.pos(); reset_signal_is(rst_bar,false);
    SC_THREAD(send_b); sensitive << clk.pos(); reset_signal_is(rst_bar,false);
    SC_THREAD(sink); sensitive << clk.pos(); reset_signal_is(rst_bar,false);
    SC_THREAD(monitor); sensitive << clk.pos(); reset_signal_is(rst_bar,false);
  }

  void send_a() {
    put_a.reset_push();
    wait();
    for (unsigned i=0; i<count_pairs; ++i) put_a.push(10+i);
  }

  void send_b() {
    put_b.reset_push();
    wait();
    for (unsigned i=0; i<count_pairs; ++i) put_b.push(80+i);
  }

  void sink() {
    out1.rdy = false;
    wait();
    if (pause) wait(6);
    out1.rdy = true;
  }

  // Predicted edges derived from stage count, ingress rule and output policy.
  int pop_at(int j) const {
#ifdef __SYNTHESIS__
    return 4+2*j+(pause && j>0 ? 2 : 0);
#else
    return 4+(F==1 ? 2*j : j)+(pause && j>=2 ? 2 : 0);
#endif
  }

  int push_at(int j) const {
    if (pause && j==0) return 7;
#ifndef __SYNTHESIS__
    if (pause && j==1) return 8;
#endif
    return pop_at(j)+1;
  }

  int issue_at(int j) const {
    if (j==0) return 4;
#ifdef __SYNTHESIS__
    return push_at(j-1)+1;
#else
    return push_at(j-1)-(pause && j==1 ? 2 : 0);
#endif
  }

  void monitor() {
    wait();
    wait();
    const int n = count_pairs;
    int accepted = 0, captured = 0, pairs = 0, sent = 0;
    for (int t=1; t<=19; ++t) {
      const bool ready = pairs<n && t>=issue_at(pairs);
      check(join.request.read()==unsigned(ready ? pairs+1 : 0), "incorrect group issue");
      check(fire(put_a)==fire(put_b) && fire(ha)==fire(hb), "symmetric stimulus diverged");
      check(fire(a)==fire(b), "split retirement");
      check(fire(a)==(pairs<n && t==pop_at(pairs)), "incorrect pair rate");
      check(fire(out1)==(sent<n && t==push_at(sent)), "incorrect output rate");
      check(out1.vld.read()==(sent<pairs), "lost or premature output");
      if (out1.vld) check(out1.dat.read()==unsigned(256*(10+sent)+80+sent), "wrong output");
      if (fire(put_a)) {
        check(qa.used.read()<F && qb.used.read()<F && put_a.dat.read()==unsigned(10+accepted)
              && put_b.dat.read()==unsigned(80+accepted), "bad admission");
        ++accepted;
      }
      if (fire(ha)) {
        check(ha.dat.read()==unsigned(10+captured) && hb.dat.read()==unsigned(80+captured),
              "bad stage-1 capture");
        ++captured;
      }
      if (fire(a)) {
        check(a.dat.read()==unsigned(10+pairs) && b.dat.read()==unsigned(80+pairs),
              "incorrect stage-3 operands");
        ++pairs;
      }
      if (fire(out1)) ++sent;
      if (join.request.read() || out1.vld)
        std::cout << name() << " edge " << t << "   request=" << join.request
                  << "   pair=" << fire(a) << "   Push V/R=" << out1.vld << "/" << out1.rdy
                  << "   paired/sent=" << pairs << "/" << sent << "\n";
      wait(100,SC_PS);
      check(qa.used.read()+sa.full[0]+sa.full[1]==unsigned(accepted-pairs) &&
            qb.used.read()+sb.full[0]+sb.full[1]==unsigned(accepted-pairs),
            "counted post-join data as input storage or lost a word");
      wait();
    }
    check(accepted==n && captured==n && pairs==n && sent==n, "stream incomplete");
    checked = true;
  }

  void trace(sc_trace_file *tf) {
    const std::string p = std::string(name())+".";
    trace_bus(tf,put_a,p+"put_a"); trace_bus(tf,put_b,p+"put_b");
    trace_bus(tf,ha,p+"ha"); trace_bus(tf,hb,p+"hb");
    trace_bus(tf,a,p+"a"); trace_bus(tf,b,p+"b");
    trace_bus(tf,out1,p+"out"); sc_trace(tf,join.request,p+"request");
    sc_trace(tf,sa.load[1],p+"move_a"); sc_trace(tf,sb.load[1],p+"move_b");
  }
};

int sc_main(int argc,char **argv) {
  simulation sim(argc,argv);
  Top<2> flow("flow",false), held("held",true);
  Top<1> shallow("shallow",false);
  sim.bind(flow); sim.bind(held); sim.bind(shallow);
  sim.start();
  sc_start(23,SC_NS);
  return sim.result(flow.checked && held.checked && shallow.checked);
}
