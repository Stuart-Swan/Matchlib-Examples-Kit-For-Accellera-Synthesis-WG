#include "dut.h"
#include "../rules_common/sim.h"

// One selected cycle bucket. Data on a non-transfer is immaterial.
struct bucket {
  unsigned req, ret, side, result;
  bool operator==(const bucket& b) const {
    return req==b.req && ret==b.ret && side==b.side && result==b.result;
  }
};

struct Top : sc_module {
  sc_in<bool> SC_NAMED(clk), SC_NAMED(rst_bar);
  msg_channel<word_t> SC_NAMED(ref_side), SC_NAMED(imp_side);
  msg_channel<word_t> SC_NAMED(ref_out), SC_NAMED(imp_out);
  sc_signal<unsigned> SC_NAMED(first_bad), SC_NAMED(count);
  dut ref, imp;
  bool checked=false;
  const bool grant, fault;

  SC_HAS_PROCESS(Top);
  Top(sc_module_name name,bool service,bool corrupt=false)
    : sc_module(name),ref("ref",false,service),imp("imp",true,service,corrupt),
      grant(service),fault(corrupt) {
    ref.clk(clk); ref.rst_bar(rst_bar); ref.side(ref_side); ref.result(ref_out);
    imp.clk(clk); imp.rst_bar(rst_bar); imp.side(imp_side); imp.result(imp_out);
#ifndef __SYNTHESIS__
    ref_side.disable_spawn_in(); imp_side.disable_spawn_in();
    ref_out.disable_spawn_in(); imp_out.disable_spawn_in();
#endif
    SC_THREAD(monitor); sensitive << clk.pos(); reset_signal_is(rst_bar,false);
  }

  static unsigned event(const msg_channel<word_t>& c) {
    return fire(c) ? c.dat.read().to_uint() : 256u;
  }

  void monitor() {
    ref_side.rdy=false; imp_side.rdy=false; ref_out.rdy=false; imp_out.rdy=false;
    first_bad=0; count=0;
    wait();
    ref_side.rdy=true; imp_side.rdy=true; ref_out.rdy=true; imp_out.rdy=true;
    wait();
    unsigned bad=0, beats=0;
    for (unsigned e=1;e<=11;++e) {
      const bucket a={event(ref.request),event(ref.reply),event(ref_side),event(ref_out)};
      const bucket b={event(imp.request),event(imp.reply),event(imp_side),event(imp_out)};
      const bucket expected={e==1 ? 3u : 256u,grant && e==7 ? 67u : 256u,
                             e%2 ? 256u : e/2,grant && e==8 ? 68u : 256u};
      check(a==expected,"logical source history");
      if (!(a==b) && !bad) bad=e;
      first_bad=bad;
      check(bad==(fault && e>=4 ? 4u : 0u),"first unequal prefix");
      check(b.req==a.req && b.ret==a.ret && b.result==a.result,"memory history");
      check(b.side==(fault && e==4 ? 0xee : a.side),"independent output data");
      if (fire(imp_side)) ++beats;
      count=beats;
      if (e>=2 && (!grant || e<=7)) check(imp.reply.rdy.read(),"client gave up");
      wait(100,SC_PS);
      const bool pending=!grant || e<7;
      check(imp.busy.read()==pending && ref.busy.read()==pending,"open read lifetime");
      check(!ref.staged.read() && imp.staged.read()==(e>=3 && pending),"hidden movement");
      if (imp.staged.read()) check(imp.slot.read()==67,"staged value");
      check(beats==e/2,"stalled memory suppressed unrelated output");
      wait();
    }
    std::cout << name() << " cuts=11 side beats=" << beats << " open=" << imp.busy.read()
              << " first mismatch=" << bad << "\n";
    checked=true;
  }

  void trace(sc_trace_file *tf) {
    const std::string p=std::string(name())+".";
    trace_bus(tf,ref.request,p+"ref_req"); trace_bus(tf,imp.request,p+"imp_req");
    trace_bus(tf,ref.reply,p+"ref_ret"); trace_bus(tf,imp.reply,p+"imp_ret");
    trace_bus(tf,ref_side,p+"ref_side"); trace_bus(tf,imp_side,p+"imp_side");
    trace_bus(tf,ref_out,p+"ref_out"); trace_bus(tf,imp_out,p+"imp_out");
    sc_trace(tf,imp.busy,p+"busy"); sc_trace(tf,imp.staged,p+"staged");
    sc_trace(tf,imp.slot,p+"slot");
    sc_trace(tf,first_bad,p+"first_bad"); sc_trace(tf,count,p+"count");
  }
};

int sc_main(int argc,char **argv) {
  simulation sim(argc,argv);
  Top a("stalled",false), b("resumed",true), c("damaged",false,true);
  sim.bind(a); sim.bind(b); sim.bind(c); sim.start(); sc_start(15,SC_NS);
  return sim.result(a.checked && b.checked && c.checked);
}
