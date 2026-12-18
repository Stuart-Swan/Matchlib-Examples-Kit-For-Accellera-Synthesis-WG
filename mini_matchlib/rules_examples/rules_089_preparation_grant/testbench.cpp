#include "dut.h"
#include "../rules_common/sim.h"
#include <memory>
#include <vector>

struct trial : sc_module {
  sc_in<bool> SC_NAMED(clk), SC_NAMED(rst_bar);
  msg_channel<word_t> SC_NAMED(p), SC_NAMED(q), SC_NAMED(dp), SC_NAMED(dq);
  edge_fifo<> fp{"fp"}, fq{"fq"};
  window w;
  producer a{"a",P}, b{"b",Q};
  unsigned rp=0,rq=0;
  bool checked=false;

  SC_HAS_PROCESS(trial);
  trial(sc_module_name name,rule r,unsigned mask,bool rev)
      : sc_module(name),w("w",r,mask,rev) {
    w.clk(clk); w.rst_bar(rst_bar);
    a.clk(clk); a.rst_bar(rst_bar); a.reached(w.reached); a.tx(p);
    b.clk(clk); b.rst_bar(rst_bar); b.reached(w.reached); b.tx(q);
    fp.clk(clk); fp.rst_bar(rst_bar); fp.put(p); fp.get(dp);
    fq.clk(clk); fq.rst_bar(rst_bar); fq.put(q); fq.get(dq);
    SC_THREAD(sink_p); sensitive << clk.pos(); reset_signal_is(rst_bar,false);
    SC_THREAD(sink_q); sensitive << clk.pos(); reset_signal_is(rst_bar,false);
    SC_THREAD(monitor); sensitive << clk.pos(); reset_signal_is(rst_bar,false);
  }
  void sink_p() { dp.reset_pop(); wait(); rp=dp.pop().to_uint(); }
  void sink_q() { dq.reset_pop(); wait(); rq=dq.pop().to_uint(); }

  void monitor() {
    // Precomputed outcomes indexed by grant rule, order, and attempted set.
    static const unsigned expected[3][2][4]={
      {{0,1,0,1},{0,1,0,1}}, {{0,0,2,2},{0,0,2,2}}, {{0,1,2,1},{0,1,2,2}}
    };
    const unsigned key=expected[w.law][w.reverse][w.want];
    const unsigned pe=(key&P) ? 3 : 4, qe=(key&Q) ? 3 : 4;
    wait(); wait();
    for (unsigned e=1;e<=7;++e) {
      check(p.vld.read()==(e==pe) && q.vld.read()==(e==qe), "Issue schedule");
      check(fire(p)==(e==pe) && fire(q)==(e==qe), "admission");
      check(fire(dp)==(e==pe+1) && fire(dq)==(e==qe+1), "independent FIFO delivery");
      if (fire(p)) check(p.dat.read()==41, "P payload");
      if (fire(q)) check(q.dat.read()==42, "Q payload");
      wait(100,SC_PS);
      check(w.reached.read()==key && w.first_step.read()==(key&(w.reverse ? Q : P)),
            "preparation cursor");
      check(fp.used.read()==unsigned(e==pe) && fq.used.read()==unsigned(e==qe), "inventory");
      wait();
    }
    check(rp==41 && rq==42, "deferred call lost");
    checked=true;
  }

  void trace(sc_trace_file *tf) {
    const std::string s=std::string(name())+".";
    sc_trace(tf,w.first_step,s+"first"); sc_trace(tf,w.reached,s+"reached");
    trace_bus(tf,p,s+"p"); trace_bus(tf,q,s+"q");
    trace_bus(tf,dp,s+"dp"); trace_bus(tf,dq,s+"dq");
  }
};

int sc_main(int argc,char **argv) {
  simulation sim(argc,argv);
  std::vector<std::unique_ptr<trial>> all;
  trial* runs[3][2][4]={};
  for (rule r:{grant_p,grant_q,first_arrival})
    for (unsigned rev=0;rev<2;++rev)
      for (unsigned mask=0;mask<4;++mask) {
        const std::string n=std::string(r==grant_p ? "fixedP" : r==grant_q ? "fixedQ" : "first")
                             +(rev ? "_qp_" : "_pq_")+std::to_string(mask);
        all.emplace_back(new trial(n.c_str(),r,mask,rev));
        runs[r][rev][mask]=all.back().get();
        sim.bind(*all.back());
      }
  sim.start(); sc_start(12,SC_NS);
  bool ok=true;
  for (const auto& t:all) ok &= t->checked;
  for (rule r:{grant_p,grant_q,first_arrival}) {
    unsigned individual[2]={}, joint[2]={};
    for (unsigned rev=0;rev<2;++rev) {
      auto row=runs[r][rev];
      individual[rev]=row[P]->w.reached.read() | row[Q]->w.reached.read();
      joint[rev]=row[P|Q]->w.reached.read();
      check(joint[rev]!=(P|Q), "double grant");
      check((individual[rev]==joint[rev])==(r!=first_arrival), "independence verdict");
    }
    check((joint[0]==joint[1])==(r!=first_arrival), "order dependence");
    check(individual[0]==individual[1], "uncontested permissions");
    std::cout << (r==grant_p ? "fixed P" : r==grant_q ? "fixed Q" : "first arrival")
              << "   union of individual steps=" << individual[0]
              << " joint PQ=" << joint[0] << " QP=" << joint[1] << "\n";
  }
  return sim.result(ok);
}
