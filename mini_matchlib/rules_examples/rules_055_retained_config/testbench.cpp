#include "dut.h"
#include "../rules_common/r2c_ledger.h"
#include <utility>
#include <vector>

struct Top : sc_module {
  sc_in<bool> SC_NAMED(clk), SC_NAMED(rst_bar);
  sc_signal<bool> SC_NAMED(clear);
  sc_signal<word_t> SC_NAMED(cfg);
  sync_channel<> SC_NAMED(sync1);
  msg_channel<word_t> SC_NAMED(report);
  sc_signal<unsigned> SC_NAMED(records), SC_NAMED(ordinal), SC_NAMED(first_error);
  dut u;
  const bool retention;
  unsigned result = 0;
  bool checked = false;

  SC_HAS_PROCESS(Top);
  Top(sc_module_name name,disposition m)
      : sc_module(name),u("u",m),retention(m==retain || m==drift) {
    u.clk(clk); u.rst_bar(rst_bar); u.cfg(cfg); u.clear(clear); u.g(sync1);
    SC_THREAD(environment); sensitive << clk.pos(); reset_signal_is(rst_bar,false);
    SC_THREAD(relay); sensitive << clk.pos(); reset_signal_is(rst_bar,false);
    SC_THREAD(sink); sensitive << clk.pos(); reset_signal_is(rst_bar,false);
    SC_THREAD(monitor); sensitive << clk.pos(); reset_signal_is(rst_bar,false);
  }

  void environment() {
    clear = false; cfg = 0; sync1.reset_push();
    wait(); wait();
    check(sync1.rdy.read(), "initial ready missing");
    cfg = 7; sync1.sync_write();        // Edge 2
    wait(2);
    clear = true;                      // Reset-only edge 5
    wait();
    clear = false;
    wait(2);
    if (sync1.rdy.read()) {
      cfg = 9; sync1.sync_write();      // Edge 8, only on renewal
    } else if (u.mode==drift) {
      cfg = 9;                         // Deliberate unlicensed change
    }
  }

  void relay() {
    report.reset_push();
    wait(); wait(10);
    report.push(u.q.read());
  }

  void sink() {
    report.reset_pop();
    wait();
    result = report.pop().to_uint();
  }

  void monitor() {
    wait(); wait();
    using log_t = std::vector<std::pair<unsigned,unsigned>>;
    log_t configs, emissions;
    unsigned governing = 0, value = 0, fault = 0;
    const bool fresh = u.mode==renew;
    const unsigned expected = fresh || u.mode==drift ? 9 : 7;
    r2c_ledger c;
    for (unsigned e=1; e<=12; ++e) {
      const bool reset = clear.read(), commit = sync1.vld && sync1.rdy;
      const unsigned pin = cfg.read().to_uint(), id = u.request.read();
      check(reset==(e==5), "local reset");
      check(id==(e<=2 ? 1u : e==4 || e==5 ? 2u : fresh && (e==7 || e==8) ? 3u : 0u),
            "stale endpoint or missing offer");
      check(sync1.rdy.read()==(id!=0 && !reset) && commit==(e==2 || (fresh && e==8)),
            "configuration handshake");
      check(u.bit_out.read() && u.bit_out.read()==bool(u.q.read()[0]), "settled parity");
      r2c_cycle cycle(c,u.bit_out.read(),!reset);
      const bool out = fire(report);
      const word_t word = report.dat.read();
      wait(100,SC_PS);
      // START is retained. The component participates again at release.
      const bool early = cycle.step(commit || reset || u.start.read());
      const bool late = cycle.step(false,true);
      check(early==(e==6) && late==(e==1), "wrong emission step");
      if (early || late) emissions.emplace_back(c.epoch,c.k);
      if (reset) {
        c.restart(e);
        if (!retention) governing = 0;
      }
      if (commit) {
        governing = id; value = pin;
        configs.emplace_back(id,pin);
      }
      // The driver declares no authorized change in the pending interval
      // until it presents the valid offer. Retention extends pin stability.
      if (governing && pin!=value && !fault) fault = e;
      check(out==(e==11), "wrong result edge");
      if (out) check(word==expected, "result word");
      check(u.binding.read()==governing && u.start.read()==(e==6), "binding or START");
      check(u.evaluated.read()==(e==3 || e==9), "missing or extra use");
      if (u.evaluated.read()) {
        if ((!governing || u.q.read()!=value) && !fault) fault = e;
        check(u.q.read()==pin, "wrong physical sample");
      }
      if (reset) check(!u.request.read() && !c.seen && c.k==1, "reset disposition");
      check(c.k==(e<6 ? 1u : 2u), "R2C ordinal lost or duplicated");
      check(configs.size()==unsigned(e>=2)+unsigned(fresh && e>=8), "invented Config");
      records = configs.size(); ordinal = c.k; first_error = fault;
      wait();
    }
    log_t target{{1,7}};
    if (fresh) target.emplace_back(3,9);
    check(configs==target && emissions==log_t{{0,1},{5,2}}, "configuration or epoch ledger");
    const unsigned bad = u.mode==drift ? 8 : u.mode==stale_use ? 9 : 0;
    check(fault==bad && result==expected, "configuration qualification verdict");
    std::cout << name() << "   Config=" << configs.size() << "   R2C=" << c.k
              << "   data=" << result << "   first invalid edge=" << fault << "\n";
    checked = true;
  }

  void trace(sc_trace_file *tf) {
    const std::string p = std::string(name())+".";
    sc_trace(tf,clear,p+"reset"); sc_trace(tf,cfg,p+"cfg");
    sc_trace(tf,sync1.vld,p+"vld"); sc_trace(tf,sync1.rdy,p+"rdy");
    sc_trace(tf,u.request,p+"request"); sc_trace(tf,u.binding,p+"binding");
    sc_trace(tf,u.start,p+"start"); sc_trace(tf,u.evaluated,p+"use");
    sc_trace(tf,u.q,p+"q"); sc_trace(tf,u.bit_out,p+"parity");
    sc_trace(tf,records,p+"records"); sc_trace(tf,ordinal,p+"ordinal");
    sc_trace(tf,first_error,p+"first_error"); trace_bus(tf,report,p+"report");
  }
};

int sc_main(int argc,char **argv) {
  simulation sim(argc,argv);
  Top a("retain",retain), b("renew",renew), c("stale",stale_use), d("drift",drift);
  sim.bind(a); sim.bind(b); sim.bind(c); sim.bind(d);
  sim.start(); sc_start(16,SC_NS);
  check(a.result==c.result && b.result==d.result, "expected equal outputs lost");
  return sim.result(a.checked && b.checked && c.checked && d.checked);
}
