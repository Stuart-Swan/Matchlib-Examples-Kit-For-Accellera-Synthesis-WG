#include "dut.h"
#include "../rules_common/sim.h"
#include <deque>

using queue_t=std::deque<unsigned>;

// Evaluate the two primitive queue effects after freezing both grants.
queue_t apply(queue_t q,bool pop_first,unsigned head,unsigned tail) {
  if (!pop_first) q.push_back(tail);
  check(!q.empty() && q.front()==head,"dequeue did not take old head");
  if (!q.empty()) q.pop_front();
  if (pop_first) q.push_back(tail);
  return q;
}

struct Top : sc_module {
  sc_in<bool> SC_NAMED(clk), SC_NAMED(rst_bar);
  msg_channel<word_t> SC_NAMED(data), SC_NAMED(permit), SC_NAMED(put), SC_NAMED(get);
  sc_signal<unsigned> SC_NAMED(first_diff), SC_NAMED(split), SC_NAMED(commute);
  adapter u;
  edge_fifo<2> fifo{"fifo"};
  const unsigned second;
  bool checked=false;

  SC_HAS_PROCESS(Top);
  Top(sc_module_name name,boundary mode,unsigned token)
    : sc_module(name),u("u",mode),second(token) {
    u.rst_bar(rst_bar); u.data(data); u.permit(permit); u.put(put);
    fifo.clk(clk); fifo.rst_bar(rst_bar); fifo.put(put); fifo.get(get);
#ifndef __SYNTHESIS__
    permit.disable_spawn_out(); get.disable_spawn_in();
#endif
    SC_THREAD(producer); sensitive << clk.pos(); reset_signal_is(rst_bar,false);
    SC_THREAD(tokens); sensitive << clk.pos(); reset_signal_is(rst_bar,false);
    SC_THREAD(monitor); sensitive << clk.pos(); reset_signal_is(rst_bar,false);
  }

  void producer() { data.reset_push(); wait(); data.push(17); data.push(34); }

  void tokens() {
    permit.vld=false; permit.dat=0; wait();
    permit.vld=true; permit.dat=1;
    do { wait(); } while (!permit.rdy.read());
    permit.vld=false;
    if (second>2) wait(second-2);
    permit.dat=2; permit.vld=true;
    do { wait(); } while (!permit.rdy.read());
    permit.vld=false;
  }

  void monitor() {
    get.rdy=false; first_diff=0; split=0; commute=0;
    wait();
    const bool plain=u.kind==ordinary, faulty=u.kind==broken;
    const unsigned read=plain ? 2 : second;
    unsigned diff=0, bad=0, tie=0;
    queue_t q;
    for (unsigned e=1;e<=7;++e) {
      get.rdy=(e>=read);
      wait();
      const bool push=fire(put), pop=fire(get);
      check(fire(data)==(e==1 || e==(faulty ? 2 : read)),"data schedule");
      check(fire(permit)==(e==1 || (!faulty && e==second)),"permit schedule");
      check(push==(e==1 || (!faulty && e==read)),"FIFO write schedule");
      check(pop==(e==read || (!faulty && e==read+1)),"FIFO read schedule");
      check(put.rdy.read()==(q.size()<2) && get.vld.read()==!q.empty(),"FIFO resources");
      if (data.rdy.read()!=(q.size()<2) && !diff) diff=e;
      if ((fire(data)!=push || (!plain && fire(permit)!=push)) && !bad) bad=e;
      first_diff=diff; split=bad;
      if (push && pop) {
        check(q.size()==1 && q.front()==17 && put.dat.read()==34,"interior snapshot");
        const queue_t a=apply(q,false,get.dat.read().to_uint(),put.dat.read().to_uint());
        const queue_t b=apply(q,true,get.dat.read().to_uint(),put.dat.read().to_uint());
        check(a==b && a==queue_t{34},"primitive effects do not commute");
        tie=e; commute=tie;
      }
      if (pop) {
        check(!q.empty() && get.dat.read()==q.front(),"delivery scoreboard");
        if (!q.empty()) q.pop_front();
      }
      if (push) q.push_back(put.dat.read().to_uint());
      wait(100,SC_PS);
      check(fifo.used.read()==q.size(),"physical occupancy");
      if (!q.empty()) check(fifo.data[0].read()==q.front(),"physical head");
    }
    check(q.empty() && tie==(faulty ? 0u : read),"missing exchange");
    check(diff==(plain || faulty ? 0u : second==2 ? 3u : 2u),"availability witness");
    check(bad==(faulty ? 2u : 0u),"partial allocation");
    std::cout << name() << " commuting exchange=" << tie << " first ready difference="
              << diff << " partial admission=" << bad << "\n";
    checked=true;
  }

  void trace(sc_trace_file *tf) {
    const std::string p=std::string(name())+".";
    trace_bus(tf,data,p+"data"); trace_bus(tf,permit,p+"permit");
    trace_bus(tf,put,p+"put"); trace_bus(tf,get,p+"get");
    sc_trace(tf,fifo.used,p+"used"); sc_trace(tf,fifo.data[0],p+"head");
    sc_trace(tf,first_diff,p+"first_diff"); sc_trace(tf,split,p+"split");
    sc_trace(tf,commute,p+"commute");
  }
};

int sc_main(int argc,char **argv) {
  simulation sim(argc,argv);
  Top a("plain",ordinary,2), b("aligned",coupled,2), c("late",coupled,3), d("partial",broken,3);
  sim.bind(a); sim.bind(b); sim.bind(c); sim.bind(d); sim.start(); sc_start(12,SC_NS);
  return sim.result(a.checked && b.checked && c.checked && d.checked);
}
