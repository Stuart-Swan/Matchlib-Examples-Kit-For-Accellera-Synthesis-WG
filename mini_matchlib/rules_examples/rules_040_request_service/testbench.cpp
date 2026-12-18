#include "dut.h"
#include "../rules_common/sim.h"
#include <array>

enum gate_kind { open_gate, delayed, dip, closed_gate };

struct Top : sc_module {
  sc_in<bool> SC_NAMED(clk), SC_NAMED(rst_bar);
  sc_signal<bool> SC_NAMED(operand), SC_NAMED(gate);
  msg_channel<word_t> SC_NAMED(put), SC_NAMED(get);
  edge_fifo<1> SC_NAMED(q);
  dut source;
  const gate_kind gating;
  const int available;
  const bool drain;
  const int first1, first2, commit;
  bool checked=false;

  SC_HAS_PROCESS(Top);
  Top(sc_module_name name,gate_kind g,int ready_at,bool fill,bool read,bool omit,
      int issue1,int issue2,int transfer)
    : sc_module(name),source("source",fill,omit),gating(g),available(ready_at),
      drain(read),first1(issue1),first2(issue2),commit(transfer) {
    q.clk(clk); q.rst_bar(rst_bar); q.put(put); q.get(get);
    source.clk(clk); source.rst_bar(rst_bar); source.out(put);
    source.operand(operand); source.gate(gate);
#ifndef __SYNTHESIS__
    get.disable_spawn_in();
#endif
    SC_THREAD(stimulus);
    sensitive << clk.pos();
    reset_signal_is(rst_bar,false);
    SC_THREAD(monitor);
    sensitive << clk.pos();
    reset_signal_is(rst_bar,false);
  }

  void stimulus() {
    gate=false; operand=false; get.rdy=false;
    wait();
    for (int t=1; t<=5; ++t) {
      gate=gating==open_gate || (gating==delayed && t>=4) || (gating==dip && t!=3);
      operand=available && t>=available;
      get.rdy=drain && t>=5;
      wait();
    }
    // The driver terminates. Inputs remain fixed thereafter.
  }

  struct request_log {
    int issue=0;
    bool outstanding=false, dropped=false, missing=false;
    void sample(int t,bool req,bool ready,bool transfer,bool eligible,bool stationary) {
      check((req && ready)==transfer,"request mapping changed Fire");
      if (outstanding && !req) dropped=true;
      if (req && !issue) issue=t;
      if (transfer) outstanding=false;
      else if (req) outstanding=true;
      if (stationary && eligible && !issue) missing=true;
    }
  };

  using state=std::array<unsigned,9>;
  state snapshot() {
    return {{source.at_site.read(),source.sent.read(),operand.read(),gate.read(),
             get.rdy.read(),q.used.read(),q.data[0].read().to_uint(),source.intent.read(),source.started.read()}};
  }

  void monitor() {
    wait(); wait();
    request_log gq1, gq2;
    int accepted=0;
    for (int t=1; t<=10; ++t) {
      const state before=snapshot();
      const bool eligible=source.at_site && !source.sent && operand;
      const bool own=source.intent.read(), raw=put.vld.read(), room=put.rdy.read();
      const bool push=fire(put);
      check(room==(q.used.read()==0),"old space");
      check(source.at_site.read()==(t>=2),"site reach");
      if (t==1) {
        check(!q.used.read(),"premature prefill");
        check(push==source.prefill && (!push || put.dat.read()==17),"prefill");
      } else {
        check(!own || eligible,"asserted without operands");
        check(raw==(own && gate) && put.dat.read()==42,"unstable descriptor or gate");
        if (push) { check(!accepted,"duplicate Push"); accepted=t; }
      }
      const bool read_old=source.prefill && drain && t==5;
      const bool read_new=drain && commit && t==(commit<5 ? 5 : commit+1);
      check(fire(get)==(read_old || read_new),"unexpected FIFO read");
      if (fire(get)) check(get.dat.read()==(read_old ? 17 : 42),"wrong FIFO word");
      wait(100,SC_PS);
      const bool stationary=t>=9;
      if (stationary) check(before==snapshot(),"tail still changing");
      if (t>=2) {
        // Two fixed mappings of the same wire trace. Never switch between
        // these interpretations during an outstanding request.
        gq1.sample(t,own,before[3] && room,push,eligible,stationary);
        gq2.sample(t,raw,room,push,eligible,stationary);
      }
      check(source.sent.read()==(commit && t>=commit),"commit or completion state");
      wait();
    }
    check(gq1.issue==first1 && gq2.issue==first2 && accepted==commit,"Issue or commit cycle");
    check(!gq1.dropped && gq2.dropped==(gating==dip),"non-withdrawal verdict");
    check(gq1.missing==source.omit && gq2.missing==(source.omit || gating==closed_gate),
          "request service at a fixed point");
    check(gq1.outstanding==(first1 && !commit) && gq2.outstanding==(first2 && !commit),
          "wrong outstanding owner");
    std::cout << name() << "  GQ1/GQ2 Issue=" << gq1.issue << "/" << gq2.issue
              << "  commit=" << accepted << " (0 absent)  missing=" << gq1.missing << "/"
              << gq2.missing << "  withdrawn=" << gq1.dropped << "/" << gq2.dropped << "\n";
    checked=true;
  }

  void trace(sc_trace_file *tf) {
    const std::string p=std::string(name())+".";
    trace_bus(tf,put,p+"put"); trace_bus(tf,get,p+"get");
    sc_trace(tf,operand,p+"operand"); sc_trace(tf,gate,p+"gate");
    sc_trace(tf,source.at_site,p+"site"); sc_trace(tf,source.intent,p+"intent");
    sc_trace(tf,source.sent,p+"sent"); sc_trace(tf,q.used,p+"used");
  }
};

int sc_main(int argc,char **argv) {
  simulation sim(argc,argv);
  // Gate, operand edge, prefill, drain, omit, GQ1 Issue, GQ2 Issue, commit
  Top a("full",open_gate,2,true,false,false,2,2,0);
  Top b("released",open_gate,2,true,true,false,2,2,6);
  Top c("later_gate",delayed,2,true,true,false,2,4,6);
  Top d("withdrawal",dip,2,true,true,false,2,2,6);
  Top e("no_request",open_gate,2,false,true,true,0,0,0);
  Top f("no_operand",open_gate,0,false,true,false,0,0,0);
  Top g("later_operand",open_gate,4,false,true,false,4,4,4);
  Top h("closed",closed_gate,2,false,true,false,2,0,0);
  Top *all[]={&a,&b,&c,&d,&e,&f,&g,&h};
  for (auto x:all) sim.bind(*x);
  sim.start(); sc_start(14,SC_NS);
  bool done=true;
  for (auto x:all) done &= x->checked;
  return sim.result(done);
}
