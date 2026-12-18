#include "dut.h"
#include "../rules_common/sim.h"
#include <vector>

struct Top : sc_module {
  sc_in<bool> SC_NAMED(clk), SC_NAMED(rst_bar);
  sc_signal<bool> SC_NAMED(local_reset);
  sc_signal<unsigned> SC_NAMED(epoch), SC_NAMED(start_key);
  msg_channel<word_t> SC_NAMED(report);
  dut u;
  const bool no_release;
  std::vector<unsigned> resets, starts;
  unsigned received = 0;
  bool checked = false;

  SC_HAS_PROCESS(Top);
  Top(sc_module_name name,bool repeat,bool forever)
    : sc_module(name),u("u",repeat),no_release(forever) {
    u.clk(clk); u.rst_bar(rst_bar); u.local_reset(local_reset); u.report(report);
    SC_THREAD(drive); sensitive << clk.pos(); reset_signal_is(rst_bar,false);
    SC_THREAD(sink); sensitive << clk.pos(); reset_signal_is(rst_bar,false);
    SC_THREAD(monitor); sensitive << clk.pos(); reset_signal_is(rst_bar,false);
  }

  void drive() {
    local_reset = false;
    wait(); wait();
    local_reset = true;
    if (no_release) return;
    wait(2);
    local_reset = false;
    wait();
    local_reset = true;    // Interrupt the first initialization.
    wait();
    local_reset = false;
  }

  void sink() {
    report.reset_pop();
    wait();
    const word_t x = report.pop();
    check(x==100, "report payload");
    ++received;
  }

  void monitor() {
    wait(); wait();
    const std::vector<unsigned> expected = no_release ? std::vector<unsigned>{2}
        : u.every_edge ? std::vector<unsigned>{2,3,5} : std::vector<unsigned>{2,5};
    unsigned key = 0;
    for (unsigned e=1; e<=10; ++e) {
      const bool asserted = e==2 || e==3 || e==5 || (no_release && e>=2);
      check(local_reset.read()==asserted, "reset waveform");
      check(fire(report)==(!no_release && e==9), "wrong startup report");
      const unsigned before = resets.size()+starts.size();
      wait(100,SC_PS);
      if (u.occurrence.read()) {
        resets.push_back(e);
        epoch = ++key;
      }
      if (u.start.read()) {
        starts.push_back(e);
        start_key = key;
      }
      const unsigned phase = asserted ? dut::held :
                             (e==4 || e==6) ? dut::initializing : dut::running;
      check(u.phase.read()==phase, "hold or initialization state");
      check(u.start.read()==(!no_release && e==7), "premature or missing START");
      unsigned due = 0;
      for (unsigned t : expected) if (t<=e) ++due;
      check(key==due, "wrong RESET key at a prefix");
      const bool preserves = before==resets.size()+starts.size();
      if (e==3) check(preserves!=u.every_edge, "misclassified asserted hold edge");
      if (e==4 || e==6) check(preserves, "invented a fact during initialization");
      if (e==7) check(preserves==no_release, "accepted a silent tail containing START");
      wait();
    }
    check(resets==expected && received==unsigned(!no_release), "wrong final inventory");
    check(start_key.read()==(no_release ? 0u : key), "START attributed to wrong epoch");
    std::cout << name() << "   RESETs=" << key << "   STARTs=" << starts.size()
              << "   startup key=" << start_key.read() << "   reports=" << received << "\n";
    checked = true;
  }

  void trace(sc_trace_file *tf) {
    const std::string p = std::string(name())+".";
    sc_trace(tf,local_reset,p+"reset"); sc_trace(tf,u.phase,p+"phase");
    sc_trace(tf,u.occurrence,p+"occurrence"); sc_trace(tf,u.start,p+"start");
    sc_trace(tf,epoch,p+"epoch"); sc_trace(tf,start_key,p+"start_key");
    trace_bus(tf,report,p+"report");
  }
};

int sc_main(int argc,char **argv) {
  simulation sim(argc,argv);
  Top entry("entry",false,false), repeat("repeat",true,false), hold("hold",false,true);
  sim.bind(entry); sim.bind(repeat); sim.bind(hold);
  sim.start(); sc_start(14,SC_NS);
  check(entry.starts==repeat.starts && entry.resets!=repeat.resets, "lost occurrence choice");
  return sim.result(entry.checked && repeat.checked && hold.checked);
}
