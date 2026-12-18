#pragma once
#include "sim.h"
#include <vector>

// Testbench only. The first two different input tuples deliberately
// collide at the result. All other rows exercise additional replacements.
static const unsigned words[3][8] = {
  {0xa3,0x13,0x24,0x45,0x56,0x67,0x78,0x89},
  {0xb5,0x25,0x71,0x82,0x93,0xa4,0xb6,0xc8},
  {0xc7,0x37,0x42,0x54,0x66,0x73,0x85,0x91}
};

// The expected retirement list fixes the trial length and the edge oracle.
// inspect() checks the particular physical topology in each testbench.cpp.
struct Top : sc_module {
  sc_in<bool> SC_NAMED(clk), SC_NAMED(rst_bar);
  dut d;
  const std::vector<int> edges;
  const int delay_index, c_edge, block_edge, second_edge;
  unsigned ledger[3][8] = {};
  unsigned admitted[3] = {}, acquired[3] = {}, retired = 0, sent = 0;
  bool checked = false;

  SC_HAS_PROCESS(Top);
  Top(sc_module_name name, std::initializer_list<int> times, unsigned cap,
      int late_index=-1, int offer=1, int hold=0, unsigned first=1, int second=0)
      : sc_module(name), d("d",times.size(),cap,first), edges(times),
        delay_index(late_index), c_edge(offer), block_edge(hold), second_edge(second) {
    d.clk(clk); d.rst_bar(rst_bar);
#ifndef __SYNTHESIS__
    d.result.disable_spawn_in();
#endif
    SC_THREAD(send_a); sensitive << clk.pos(); reset_signal_is(rst_bar,false);
    SC_THREAD(send_b); sensitive << clk.pos(); reset_signal_is(rst_bar,false);
    SC_THREAD(send_c); sensitive << clk.pos(); reset_signal_is(rst_bar,false);
    SC_THREAD(sink); sensitive << clk.pos(); reset_signal_is(rst_bar,false);
    SC_THREAD(monitor); sensitive << clk.pos(); reset_signal_is(rst_bar,false);
  }

  void wait_for_offer(unsigned i,unsigned j) {
    const int edge = (i==2 && int(j)==delay_index) ? c_edge : (j==1 ? second_edge : 0);
    if (edge>0) while (sc_time_stamp()<sc_time(5+edge,SC_NS)) wait();
  }
  void send_a() {
    d.pa.reset_push(); wait();
    for (unsigned j=0; j<edges.size(); ++j) { wait_for_offer(0,j); d.pa.push(words[0][j]); }
  }
  void send_b() {
    d.pb.reset_push(); wait();
    for (unsigned j=0; j<edges.size(); ++j) { wait_for_offer(1,j); d.pb.push(words[1][j]); }
  }
  void send_c() {
    d.pc.reset_push(); wait();
    for (unsigned j=0; j<edges.size(); ++j) {
      wait_for_offer(2,j);
      d.pc.push(words[2][j]);
    }
  }
  void sink() {
    d.result.rdy = false;
    wait();
    for (int t=1; t<=25; ++t) {
      d.result.rdy = t!=block_edge;
      wait();
    }
  }

  // Keyed logical returns come from actual admissions. The arithmetic
  // oracle works on the original tuple, independently of the DUT caches.
  unsigned raw(unsigned i,unsigned j) const {
    check(j<admitted[i] && j<8, "unadmitted owner");
    return j<8 ? ledger[i][j] : 0;
  }
  unsigned value(unsigned j) const {
    return (raw(0,j)%16 + 16*(raw(1,j)%16) + 32*(raw(2,j)%16))%256;
  }

  void inspect(int t);
  void trace_path(sc_trace_file *tf,const std::string& p);

  void monitor() {
    wait();
    wait();
    msg_channel<word_t> *in[] = {&d.pa,&d.pb,&d.pc};
    msg_channel<word_t> *head[] = {&d.ha,&d.hb,&d.hc};
    msg_channel<word_t> *leg[] = {&d.ta,&d.tb,&d.tc};
    ingress *fifo[] = {&d.qa,&d.qb,&d.qc};
    const unsigned n = edges.size();
    for (int t=1; t<=edges.back()+4; ++t) {
      const bool pop = d.retire.read(), push = fire(d.result);
      check(pop==(retired<n && t==edges[retired]), "unexpected retirement edge");
      check(d.pop.pending.read()==(unsigned(t)>=d.pop.first_issue && sent==retired && retired<n), "wrong U reservation");
      check(d.result.vld.read()==(retired!=sent) && d.pop.full.read()==(retired!=sent),
            "wrong U ownership");
      check(push==(sent<retired && t!=block_edge), "wrong dependent Push");
      if (d.result.vld) check(d.result.dat.read()==value(sent), "held output changed");
      for (unsigned i=0; i<3; ++i) {
        const unsigned q = admitted[i]-acquired[i], inventory = admitted[i]-retired;
        check(fifo[i]->q.read()==q && q<=2 && fifo[i]->outstanding.read()==inventory,
              "incorrect FIFO count or item charge");
        const unsigned cap = fifo[i]->cap;
        check(!cap || inventory<=cap, "credit exceeded");
        check(in[i]->rdy.read()==(q<2 && (!cap || inventory<cap)), "old-space/credit test");
        check(head[i]->vld.read()==(q!=0), "head availability");
        if (q) check(head[i]->dat.read()==raw(i,acquired[i]), "wrong old ingress head");
        check(fire(*leg[i])==pop, "partial terminal handshake");
        if (pop) check(acquired[i]>retired, "returned a newly acquired member");
      }
      inspect(t);  // Uses only the admission and movement history before this edge.
      if (pop) {
        std::cout << name() << " edge " << t << "   group " << retired
                  << "   logical=(" << raw(0,retired) << "," << raw(1,retired)
                  << "," << raw(2,retired) << ")   result=" << value(retired) << "\n";
        ++retired;
      }
      if (push) ++sent;
      for (unsigned i=0; i<3; ++i) {
        if (fire(*head[i])) ++acquired[i];
        if (fire(*in[i])) {
          const unsigned j = admitted[i]++;
          check(j<n && j<8 && in[i]->dat.read()==words[i][j], "admission payload");
          if (j<8) ledger[i][j] = in[i]->dat.read().to_uint();
        }
      }
      wait(100,SC_PS);
      if (pop) check(d.pop.full && d.pop.u.read()==value(retired-1), "incorrect new U");
      wait();
    }
    check(retired==n && sent==n, "missing result");
    for (int i=0; i<3; ++i) check(admitted[i]==n && acquired[i]==n, "missing input");
    check(value(0)==51 && value(1)==51 && raw(0,0)!=raw(0,1), "lost distinct owners");
    checked = true;
  }

  void trace(sc_trace_file *tf) {
    const std::string p = std::string(name())+".";
    trace_bus(tf,d.pa,p+"pa"); trace_bus(tf,d.pb,p+"pb"); trace_bus(tf,d.pc,p+"pc");
    trace_bus(tf,d.ha,p+"ha"); trace_bus(tf,d.hb,p+"hb"); trace_bus(tf,d.hc,p+"hc");
    trace_bus(tf,d.ta,p+"ta"); trace_bus(tf,d.tb,p+"tb"); trace_bus(tf,d.tc,p+"tc");
    trace_bus(tf,d.result,p+"result");
    sc_trace(tf,d.pop.pending,p+"pending"); sc_trace(tf,d.pop.u,p+"u");
    sc_trace(tf,d.retire,p+"retire");
    sc_trace(tf,d.qa.outstanding,p+"count_a"); sc_trace(tf,d.qb.outstanding,p+"count_b");
    sc_trace(tf,d.qc.outstanding,p+"count_c");
    trace_path(tf,p);
  }
};
