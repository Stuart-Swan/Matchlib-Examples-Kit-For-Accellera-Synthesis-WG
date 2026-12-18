#include "dut.h"
#include "../rules_common/sim.h"
#include <connections_rand_stall.h>
#include <array>

constexpr unsigned total=64, horizon=345;
unsigned byte_for(unsigned id) { return 3+7*((id-1)/2); }

struct Top : sc_module {
  sc_in<bool> SC_NAMED(clk), SC_NAMED(rst_bar);
  msg_channel<token> SC_NAMED(input);
  msg_channel<pair_t> SC_NAMED(result);
  sc_signal<unsigned> SC_NAMED(first_bad);
  dut u;
  const bool paced;
  std::array<unsigned,total> payload{}, timing{};
  bool checked=false;

  SC_HAS_PROCESS(Top);
  Top(sc_module_name name,bool stalls,bool fault=false)
    : sc_module(name),u("u",fault),paced(stalls) {
    u.clk(clk); u.rst_bar(rst_bar); u.input(input); u.result(result);
#ifndef __SYNTHESIS__
    result.disable_spawn_in();
#endif
    SC_THREAD(source); sensitive << clk.pos(); reset_signal_is(rst_bar,false);
    SC_THREAD(sink); sensitive << clk.pos(); reset_signal_is(rst_bar,false);
    SC_THREAD(monitor); sensitive << clk.pos(); reset_signal_is(rst_bar,false);
  }

  void source() {
    input.reset_push(); wait();
    for (unsigned id=1;id<=total;++id) input.push((id<<8) | byte_for(id));
  }

  void sink() {
    pacer_v2 pacer(0.54f,0.65f);
    pacer.gen1.pathname="fork.join.sink";
    result.rdy=false; wait();
    if (paced) wait(10);
    for (unsigned i=0;i<total;++i) {
      unsigned gap=0;
      if (paced) while (gap<4 && pacer.tic()) ++gap;
      if (gap) wait(gap);
      result.rdy=true;
      do { wait(); } while (!result.vld.read());
      result.rdy=false;
    }
  }

  void monitor() {
    first_bad=0;
    wait(); wait();
    unsigned in=0, out=0, bad=0, stalled=0, held_data=0, peak=0;
    bool held=false;
    std::array<unsigned,total> launched{};
    for (unsigned e=1;e<=horizon;++e) {
      const bool send=fire(result);
      check(fire(u.fast)==send && fire(u.slow)==send,"partial join");
      if (held) check(result.vld.read() && result.dat.read()==held_data,"stalled pair changed");
      held=result.vld.read() && !result.rdy.read();
      if (held) { ++stalled; held_data=result.dat.read().to_uint(); }
      if (fire(input)) {
        ++in;
        if (in>total) { check(false,"extra input"); return; }
        check(input.dat.read()==(in<<8)+byte_for(in),"source order");
        launched[in-1]=e;
      }
      if (send) {
        ++out;
        if (out>in) { check(false,"output without input"); return; }
        const unsigned v=result.dat.read().to_uint();
        const unsigned left=v>>24, right=(v>>8)&255;
        const unsigned x=byte_for(out);
        const unsigned bytes=((v>>8)&0xff00) | (v&255);
        check(bytes==(((x+1)%256)*256+(3*x+5)%256),"arithmetic mismatch");
        check(e>=launched[out-1]+latency,"shortened long path");
        if (left!=out || right!=out) {
          check(!bad && u.duplicate && out==18 && left==17 && right==18,"wrong occurrence");
          bad=out; first_bad=bad;
        }
        payload[out-1]=bytes; timing[out-1]=e;
      }
      if (!paced) check(send==(e>latency && e<=total+latency),"unstalled rate");
      wait(100,SC_PS);
      unsigned slow_count=0;
      for (unsigned j=0;j<latency;++j) slow_count+=u.occupied[j].read();
      check(u.count.read()==in-out && slow_count==in-out,"fork inventory");
      peak=std::max(peak,in-out);
      wait();
    }
    check(in==total && out==total && peak==latency && !held,"drain and overlap");
    check(bad==(u.duplicate ? 18u : 0u) && bool(stalled)==paced,"control coverage");
    std::cout << name() << " pairs=" << out << " peak=" << peak << " stalled=" << stalled
              << " last=" << timing.back() << " first bad tag=" << bad << "\n";
    checked=true;
  }

  void trace(sc_trace_file *tf) {
    const std::string p=std::string(name())+".";
    trace_bus(tf,input,p+"input"); trace_bus(tf,result,p+"result");
    trace_bus(tf,u.fast,p+"fast"); trace_bus(tf,u.slow,p+"slow");
    sc_trace(tf,u.count,p+"count"); sc_trace(tf,u.advance,p+"advance");
    sc_trace(tf,first_bad,p+"first_bad");
  }
};

int sc_main(int argc,char **argv) {
  simulation sim(argc,argv);
  Top a("base",false), b("paced",true), c("repeat",true), d("wrong",true,true);
  sim.bind(a); sim.bind(b); sim.bind(c); sim.bind(d); sim.start(); sc_start(int(horizon)+6,SC_NS);
  check(a.payload==b.payload && b.payload==c.payload && c.payload==d.payload,"payload histories");
  check(a.timing!=b.timing && b.timing==c.timing && c.timing==d.timing,"timing replay");
  return sim.result(a.checked && b.checked && c.checked && d.checked);
}
