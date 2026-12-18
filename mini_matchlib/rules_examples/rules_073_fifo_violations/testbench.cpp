#include "dut.h"
#include "../rules_common/sim.h"

struct Top : sc_module {
  sc_in<bool> SC_NAMED(clk), SC_NAMED(rst_bar);
  msg_channel<word_t> SC_NAMED(put), SC_NAMED(get);
  sc_signal<unsigned> SC_NAMED(tl2), SC_NAMED(tl3);
  dut u;
  const bool preload;
  unsigned p_edge = 0, d_edge = 0, lost = 0, illegal = 0;
  bool checked = false;

  SC_HAS_PROCESS(Top);
  Top(sc_module_name name,bool filled,variant v)
    : sc_module(name),u("u",v),preload(filled) {
    u.clk(clk); u.rst_bar(rst_bar); u.put(put); u.get(get);
#ifndef __SYNTHESIS__
    get.disable_spawn_in();
#endif
    SC_THREAD(sender); sensitive << clk.pos(); reset_signal_is(rst_bar,false);
    SC_THREAD(reader); sensitive << clk.pos(); reset_signal_is(rst_bar,false);
    SC_THREAD(monitor); sensitive << clk.pos(); reset_signal_is(rst_bar,false);
  }

  void sender() {
    put.reset_push(); wait();
    if (preload) put.push(17);
    else wait();
    put.push(42);
    while (true) wait();
  }

  void reader() {
    get.rdy = false; wait(); wait();
    get.rdy = true;
    do { wait(); } while (!get.vld.read());
    get.rdy = false;
  }

  void monitor() {
    tl2 = 0; tl3 = 0;
    wait(); wait();
    bool occupied = false;
    unsigned old = 0;
    for (unsigned e=1; e<=6; ++e) {
      const bool p=fire(put), d=fire(get);
      check(u.full.read()==occupied, "entry inventory");
      if (occupied) check(u.head.read()==old, "wrong stored head");
      check(put.vld.read()==(e==1 ? preload : !p_edge), "Push persistence");
      check(get.rdy.read()==(e>=2 && !d_edge), "reader persistence");
      if (put.vld.read()) check(put.dat.read()==(e==1 ? 17 : 42), "Push data");
      if (p && e>=2) p_edge=e;
      if (d) {
        d_edge=e;
        check(get.dat.read()==(preload ? 17 : 42), "reader received wrong word");
      }
      // Check legality on entry, even if the net fill change is zero.
      if (!illegal && ((p && occupied) || (d && !occupied))) illegal=e;
      if (p) old = put.dat.read().to_uint();
      wait(100,SC_PS);
      // Compare the sampled overlaps with the actual state transition.
      const bool write = u.pushed.read(), remove = u.popped.read();
      if (!lost && (write!=p || remove!=d)) lost=e;
      check(write==p && remove==(d && u.mode!=veto_pop), "unexpected update");
      if (write!=remove) occupied=write;
      check(u.full.read()==occupied, "incorrect storage update");
      tl2 = lost; tl3 = illegal;
      wait();
    }
    const bool bypass = u.mode==fall_through, replace = u.mode==replace_full;
    const bool veto = u.mode==veto_pop;
    check(p_edge==(veto ? 0u : preload && !replace ? 3u : 2u), "second Push timing");
    check(d_edge==(!preload && !bypass ? 3u : 2u), "Pop sample timing");
    check(illegal==((bypass || replace) ? 2u : 0u), "old capacity diagnosis");
    check(lost==(veto ? 2u : 0u), "transfer equation diagnosis");
    check(occupied==preload, "end inventory");
    if (occupied) check(u.head.read()==(veto ? 17 : 42), "final head");
    std::cout << name() << "   target Push=" << p_edge << " Pop overlap=" << d_edge
              << " TL2=" << lost << " TL3=" << illegal << "\n";
    checked = true;
  }

  void trace(sc_trace_file *tf) {
    const std::string p = std::string(name())+".";
    trace_bus(tf,put,p+"put"); trace_bus(tf,get,p+"get");
    sc_trace(tf,u.full,p+"full"); sc_trace(tf,u.head,p+"head");
    sc_trace(tf,u.pushed,p+"pushed"); sc_trace(tf,u.popped,p+"popped");
    sc_trace(tf,tl2,p+"tl2"); sc_trace(tf,tl3,p+"tl3");
  }
};

int sc_main(int argc,char **argv) {
  simulation sim(argc,argv);
  Top a("empty",false,normal), b("full",true,normal), c("bypass",false,fall_through);
  Top d("replace",true,replace_full), f("veto",true,veto_pop);
  sim.bind(a); sim.bind(b); sim.bind(c); sim.bind(d); sim.bind(f);
  sim.start(); sc_start(12,SC_NS);
  return sim.result(a.checked && b.checked && c.checked && d.checked && f.checked);
}
