#include "dut.h"
#include "../rules_common/sim.h"

struct Top : sc_module {
  sc_in<bool> SC_NAMED(clk), SC_NAMED(rst_bar);
  msg_channel<word_t> SC_NAMED(link), SC_NAMED(report);
  sc_signal<unsigned> SC_NAMED(send_misses);
  sc_signal<bool> SC_NAMED(sent);
  dut collector;
  const unsigned send_mask;
  unsigned history[2] = {}, received = 0;
  bool checked = false;

  SC_HAS_PROCESS(Top);
  Top(sc_module_name name,unsigned writers,unsigned readers)
      : sc_module(name), collector("collector",readers), send_mask(writers) {
    collector.clk(clk); collector.rst_bar(rst_bar);
    collector.in1(link); collector.report(report);
#ifndef __SYNTHESIS__
    link.disable_spawn_out();   // Both endpoints sample exactly one edge per attempt.
#endif
    SC_THREAD(produce); sensitive << clk.pos(); reset_signal_is(rst_bar,false);
    SC_THREAD(consume); sensitive << clk.pos(); reset_signal_is(rst_bar,false);
    SC_THREAD(monitor); sensitive << clk.pos(); reset_signal_is(rst_bar,false);
  }

  bool try_send() {
#ifdef __SYNTHESIS__
    return link.push_nb(0x5a);
#else
    link.dat = 0x5a;
    link.vld = true;
    wait();
    link.vld = false;
    return link.rdy.read();
#endif
  }

  void produce() {
#ifdef __SYNTHESIS__
    link.reset_push();
#else
    link.vld = false; link.dat = 0;
#endif
    sent = false; send_misses = 0;
    wait();
    unsigned failures = 0;
    for (unsigned bit=1; bit<=128; bit<<=1) {
      if (!(send_mask & bit)) { wait(); continue; }
      if (try_send()) { sent = true; return; }
      send_misses = ++failures;
    }
  }

  void consume() {
    report.reset_pop();
    wait();
    for (int j=0; j<2; ++j) {
      const word_t item = report.pop();
      history[received++] = item.to_uint();
    }
  }

  void monitor() {
    wait();
    wait();
    unsigned wf = 0, rf = 0;
    int hit = 0;
    for (int t=1; t<=10; ++t) {
      const unsigned bit = 1u<<(t-1);
      const bool w = !hit && (send_mask & bit);
      const bool r = !hit && (collector.attempts & bit);
      check(link.vld.read()==w && link.rdy.read()==r, "wrong one-cycle attempt");
      if (w) check(link.dat.read()==0x5a, "wrong offered byte");
      if (w && r) hit = t;
      else { wf += w; rf += r; }
      const bool data_due = hit && t==hit+1;
      const bool count_due = hit && t==hit+2;
      check(fire(report)==(data_due || count_due), "early or missing report");
      if (fire(report)) check(report.dat.read()==(data_due ? 0x5au : rf), "wrong report");
      wait(100,SC_PS);
      check(send_misses.read()==wf && collector.misses.read()==rf, "wrong failure count");
      check(sent.read()==bool(hit) && collector.got.read()==bool(hit), "unilateral success");
      wait();
    }
    check(received==(hit ? 2u : 0u), "unexpected report count");
    if (hit) check(history[0]==0x5a && history[1]==rf, "consumer saw different history");
    std::cout << name() << "   failed writes/reads=" << wf << "/" << rf
              << "   transfer=" << (hit ? std::to_string(hit) : "none through 10") << "\n";
    checked = true;
  }

  void trace(sc_trace_file *tf) {
    const std::string p = std::string(name())+".";
    trace_bus(tf,link,p+"link"); trace_bus(tf,report,p+"report");
    sc_trace(tf,send_misses,p+"send_misses"); sc_trace(tf,collector.misses,p+"read_misses");
    sc_trace(tf,sent,p+"sent"); sc_trace(tf,collector.got,p+"got");
  }
};

int sc_main(int argc,char **argv) {
  simulation sim(argc,argv);
  Top once("once",0x08,0x08);    // Both on 4.
  Top retry("retry",0x08,0x0e); // Reader tries on 2, 3 and 4.
  Top meet("meet",0x0a,0x0c);   // Writer tries on 2, reader on 3, then both on 4.
  Top apart("apart",0xaa,0x55); // Even writes and odd reads through 8.
  sim.bind(once); sim.bind(retry); sim.bind(meet); sim.bind(apart);
  sim.start();
  sc_start(14,SC_NS);
  check(once.history[0]==retry.history[0] && once.history[1]==0 &&
        retry.history[1]==2 && meet.history[1]==1, "retry distinction lost");
  check(apart.received==0 && apart.send_misses.read()==4 && apart.collector.misses.read()==4,
        "disjoint attempts unexpectedly met");
  std::cout << "First report byte agrees. Retry counts differ (expected).\n";
  return sim.result(once.checked && retry.checked && meet.checked && apart.checked);
}
