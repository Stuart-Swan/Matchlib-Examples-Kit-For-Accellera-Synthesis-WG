#include "dut.h"
#include "../rules_common/sim.h"

struct Top : sc_module {
  sc_in<bool> SC_NAMED(clk), SC_NAMED(rst_bar);
  sc_signal<word_t> SC_NAMED(cfg);
  msg_channel<word_t> SC_NAMED(request), SC_NAMED(result);
  sync_channel<> SC_NAMED(update);
  sc_signal<unsigned> SC_NAMED(bad_offer), SC_NAMED(bad_change);
  dut u;
  const bool premature;
  const unsigned delay;
  unsigned answer=0;
  bool checked=false;

  SC_HAS_PROCESS(Top);
  Top(sc_module_name name,protection p,bool early=false,unsigned extra=0)
    : sc_module(name),u("u",p),premature(early),delay(extra) {
    u.clk(clk); u.rst_bar(rst_bar); u.cfg(cfg); u.request(request);
    u.update(update); u.result(result);
    SC_THREAD(ask); sensitive << clk.pos(); reset_signal_is(rst_bar,false);
    SC_THREAD(supply); sensitive << clk.pos(); reset_signal_is(rst_bar,false);
    SC_THREAD(sink); sensitive << clk.pos(); reset_signal_is(rst_bar,false);
    SC_THREAD(monitor); sensitive << clk.pos(); reset_signal_is(rst_bar,false);
  }

  void ask() { request.reset_push(); wait(); request.push(1); }
  void sink() { result.reset_pop(); wait(); answer=result.pop().to_uint(); }

  void supply() {
    update.reset_push(); cfg=3; wait(); wait();
    if (premature) cfg=7;                 // Wrongly interpret the request as authority.
    while (!update.rdy.read()) wait();
    if (delay) wait(delay);
    cfg=7;
    update.sync_write();
  }

  void monitor() {
    bad_offer=0; bad_change=0;
    wait(); wait();
    const unsigned first=u.policy==drain ? 7 : 2;
    const unsigned commit=first+1+delay;
    unsigned offer_error=0, change_error=0, prev=3;
    bool authorized=false;
    for (unsigned e=1;e<=11;++e) {
      const bool ready=update.rdy.read(), valid=update.vld.read();
      check(fire(request)==(e==1),"update request");
      check(ready==(e>=first && e<=commit) && valid==(e==commit),"held offer or commit");
      if (ready && !u.finished.read() && !u.isolated.read() && !offer_error) offer_error=e;
      if (cfg.read()!=prev && !authorized && !change_error) change_error=e;
      bad_offer=offer_error; bad_change=change_error;
      prev=cfg.read().to_uint();
      authorized=ready && !valid;
      check(prev==(e>=(premature ? 2 : commit) ? 7u : 3u),"configuration waveform");
      check(fire(result)==(e==6),"old result timing");
      wait(100,SC_PS);
      check(u.accepted.read() && u.finished.read()==(e>=5),"request and work lifecycle");
      check(u.isolated.read()==(u.policy==retain),"operand isolation");
      if (u.isolated.read()) check(u.saved.read()==3,"lost old operand");
      check(u.next_value.read()==(e>=commit ? 7 : 0),"new job configuration");
      wait();
    }
    const bool wrong=premature || (u.policy==exposed && commit<=5);
    check(offer_error==(u.policy==exposed ? 2u : 0u),"unsafe first offer");
    check(change_error==(premature ? 2u : 0u),"unauthorized input change");
    check(u.old_used.read()==(wrong ? 7 : 3) && answer==(wrong ? 28u : 12u),"old job value");
    std::cout << name() << " request=1 ready=" << first << " sync=" << commit
              << " old result=" << answer << " unsafe ready=" << offer_error
              << " early change=" << change_error << "\n";
    checked=true;
  }

  void trace(sc_trace_file *tf) {
    const std::string p=std::string(name())+".";
    trace_bus(tf,request,p+"request"); trace_bus(tf,result,p+"result");
    sc_trace(tf,cfg,p+"cfg"); sc_trace(tf,update.rdy,p+"ready"); sc_trace(tf,update.vld,p+"valid");
    sc_trace(tf,u.isolated,p+"isolated"); sc_trace(tf,u.finished,p+"finished");
    sc_trace(tf,u.saved,p+"saved"); sc_trace(tf,u.old_used,p+"old_used");
    sc_trace(tf,u.next_value,p+"next_value"); sc_trace(tf,bad_offer,p+"bad_offer");
    sc_trace(tf,bad_change,p+"bad_change");
  }
};

int sc_main(int argc,char **argv) {
  simulation sim(argc,argv);
  Top a("drain",drain), b("saved",retain), c("too_soon",drain,true),
      d("unsafe",exposed), e("lucky",exposed,false,4);
  sim.bind(a); sim.bind(b); sim.bind(c); sim.bind(d); sim.bind(e);
  sim.start(); sc_start(15,SC_NS);
  check(b.answer==e.answer && b.bad_offer.read()!=e.bad_offer.read(),"masked offer hazard");
  return sim.result(a.checked && b.checked && c.checked && d.checked && e.checked);
}
