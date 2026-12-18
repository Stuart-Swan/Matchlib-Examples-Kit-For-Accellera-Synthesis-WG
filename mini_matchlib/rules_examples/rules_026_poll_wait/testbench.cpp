#include "dut.h"
#include "../rules_common/small_order.h"

struct Top : sc_module {
  sc_in<bool> SC_NAMED(clk), SC_NAMED(rst_bar);
  msg_channel<word_t> SC_NAMED(put), SC_NAMED(get);
  edge_fifo<1> SC_NAMED(q);
  dut writer;
  bool checked = false;

  SC_HAS_PROCESS(Top);
  Top(sc_module_name name, trial_kind k) : sc_module(name), writer("writer",k) {
    q.clk(clk); q.rst_bar(rst_bar); q.put(put); q.get(get);
    writer.clk(clk); writer.rst_bar(rst_bar); writer.out(put);
#ifndef __SYNTHESIS__
    get.disable_spawn_in();
#endif
    SC_THREAD(monitor);
    sensitive << clk.pos();
    reset_signal_is(rst_bar,false);
  }

  void monitor() {
    get.rdy = false;
    wait(); wait();
    const bool filled = writer.mode == miss;
    const bool must_finish = writer.mode == blocking || writer.mode == prepared;
    const unsigned P=1, S=2;
    small_order history;
    int issue=0, commit=0, release=0;
    for (int t=1; t<=5; ++t) {
      check(put.vld.read()==((filled && t==1) || t==2), "wrong request interval");
      if (put.vld && put.dat.read()==0x42) {
        check(!issue, "extra attempt");
        issue=t;
        if (fire(put)) { commit=t; history.commit(P); }
      }
      if (filled && t==1) check(fire(put) && put.dat.read()==0x11, "filler");
      check(fire(get)==(t==4), "readback edge");
      if (fire(get)) check(get.dat.read()==(filled ? 0x11 : 0x42), "wrong stored byte");
      get.rdy = t==3;
      wait(100, SC_PS);
      check(writer.decided.read()==(t>=2), "decision cycle");
      check(writer.success.read()==(commit!=0), "result disagrees with handshake");
      if (!release && writer.released) { release=t; history.commit(S); }
      check(writer.released.read()==(t>=(writer.mode==prepared ? 2 : 3)), "unary target");
      wait();
    }
    check(issue==2 && issue<=release && commit==(filled ? 0 : 2), "R3 or decision");
    if (must_finish) {
      check(commit && commit<=release, "blocking predecessor absent at release");
      history.link(P,S);
    }
    history.close();
    const auto cuts=history.ideals(P|S);
    if (filled) check(cuts==std::set<unsigned>{0,S}, "failed attempt is not a vertex");
    else if (must_finish) check(cuts==std::set<unsigned>{0,P,P|S}, "blocking fence");
    else check(cuts==std::set<unsigned>{0,P,S,P|S}, "unjustified poll order");
    std::cout << name() << "  Issue=" << issue << "  P=" << commit
              << " (0 absent)  S=" << release << "  ideals=" << cuts.size()
              << "  S alone=" << cuts.count(S) << "\n";
    checked=true;
  }

  void trace(sc_trace_file *tf) {
    const std::string p=std::string(name())+".";
    trace_bus(tf,put,p+"put"); trace_bus(tf,get,p+"get");
    sc_trace(tf,writer.decided,p+"decided"); sc_trace(tf,writer.success,p+"success");
    sc_trace(tf,writer.released,p+"released");
  }
};

int sc_main(int argc,char **argv) {
  simulation sim(argc,argv);
  Top a("poll_ok",poll), b("poll_miss",miss), c("block",blocking), d("tie",prepared);
  sim.bind(a); sim.bind(b); sim.bind(c); sim.bind(d);
  sim.start(); sc_start(9,SC_NS);
  return sim.result(a.checked && b.checked && c.checked && d.checked);
}
