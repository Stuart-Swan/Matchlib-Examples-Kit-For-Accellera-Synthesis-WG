#include "dut.h"
#include "../rules_common/small_order.h"

struct Top : sc_module {
  sc_in<bool> SC_NAMED(clk), SC_NAMED(rst_bar);
  msg_channel<word_t> SC_NAMED(a), SC_NAMED(b), SC_NAMED(c), SC_NAMED(d);
  edge_fifo<1> SC_NAMED(q1), SC_NAMED(q2);
  sync_channel<> SC_NAMED(pair1);
  dut actors;
  bool checked=false;

  SC_HAS_PROCESS(Top);
  Top(sc_module_name name,bool pb,bool tb,bool same=false)
    : sc_module(name), actors("actors",pb,tb,same) {
    actors.clk(clk); actors.rst_bar(rst_bar);
    actors.first(a); actors.back(b); actors.other(c);
    actors.left(pair1); actors.right(pair1);
    q1.clk(clk); q1.rst_bar(rst_bar); q1.put(a); q1.get(b);
    q2.clk(clk); q2.rst_bar(rst_bar); q2.put(c); q2.get(d);
#ifndef __SYNTHESIS__
    d.disable_spawn_in();
#endif
    SC_THREAD(monitor);
    sensitive << clk.pos();
    reset_signal_is(rst_bar,false);
  }

  void monitor() {
    d.rdy=false;
    wait(); wait();
    const unsigned P=1, S=2, T=4;
    small_order causal, canonical;
    int p=0,s=0,t=0;
    for (int edge=1; edge<=6; ++edge) {
      const bool sync=pair1.vld && pair1.rdy;
      check(a.vld.read()==(edge==1) && fire(a)==(edge==1), "P issue or commit");
      check(pair1.vld.read()==(edge==2 || edge==3), "paired offer lost");
      check(pair1.rdy.read()==(edge==3), "peer readiness");
      check(b.rdy.read()==(edge==4 && actors.consume), "Pop issue");
      check(c.vld.read()==(edge==4 && !actors.consume), "Push issue");
      if (fire(a)) {
        check(a.dat.read()==0x31, "P payload");
        p=edge; canonical.commit(P);
      }
      if (sync) { s=edge; canonical.commit(S); }  // One unit for both ends.
      if (b.rdy || c.vld) check(s && edge>s, "T issued too early");
      if (fire(b) || fire(c)) {
        check(fire(b)!=fire(c), "two T commits");
        check(fire(b) ? b.dat.read()==0x31 : c.dat.read()==0x52, "T payload");
        t=edge; canonical.commit(T);
      }
      wait(100,SC_PS);
      check(actors.p_ok.read()==(edge>=1) && actors.t_ok.read()==(edge>=4),
            "call result or decision cycle");
      check(actors.left_done.read()==(edge>=3) && actors.right_done.read()==(edge>=3),
            "unequal synchronization endpoints");
      wait();
    }
    check(p==1 && s==3 && t==4, "wrong occurrence clocks");
    causal=canonical;
    // Appendix G on the two fixed local paths, with the pair contracted.
    causal.link(P,S); causal.link(S,T); causal.close();
    check(causal.pred[T] & P, "missing causal path");

    if (actors.p_block) canonical.link(P,S);
    canonical.link(S,T);                       // E5, both kinds of T
    if (actors.consume) canonical.link(P,T);   // E4, the same FIFO word
    canonical.close();
    check(canonical.pred[S]==(actors.p_block ? P : 0), "incorrect incoming E5 edge");
    check(canonical.pred[T] & S, "missing outgoing E5 edge");
    const auto visible=canonical.ideals(P|T);
    if (actors.consume || actors.p_block)
      check(visible==std::set<unsigned>{0,P,P|T}, "lost retained order");
    else
      check(visible==std::set<unsigned>{0,P,T,P|T}, "spurious retained order");
    std::cout << name() << "  P,S,T=" << p << "," << s << "," << t
              << "  causal P->T=" << bool(causal.pred[T]&P)
              << "  after hiding S: canonical P<T=" << bool(canonical.pred[T]&P)
              << "  ideals=" << visible.size() << "\n";
    checked=true;
  }

  void trace(sc_trace_file *tf) {
    const std::string p=std::string(name())+".";
    trace_bus(tf,a,p+"P"); trace_bus(tf,b,p+"read"); trace_bus(tf,c,p+"write");
    sc_trace(tf,pair1.vld,p+"sync_vld"); sc_trace(tf,pair1.rdy,p+"sync_rdy");
    sc_trace(tf,actors.left_done,p+"left_done"); sc_trace(tf,actors.right_done,p+"right_done");
    sc_trace(tf,actors.p_ok,p+"p_ok"); sc_trace(tf,actors.t_ok,p+"t_ok");
  }
};

int sc_main(int argc,char **argv) {
  simulation sim(argc,argv);
  Top nn("nb_nb",false,false), nb("nb_block",false,true);
  Top bn("block_nb",true,false), bb("block_block",true,true);
  Top fifo("shared_word",false,true,true);
  sim.bind(nn); sim.bind(nb); sim.bind(bn); sim.bind(bb); sim.bind(fifo);
  sim.start(); sc_start(10,SC_NS);
  return sim.result(nn.checked && nb.checked && bn.checked && bb.checked && fifo.checked);
}
