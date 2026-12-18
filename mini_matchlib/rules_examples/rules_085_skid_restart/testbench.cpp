#include "dut.h"
#include "../rules_common/sim.h"

struct trial : sc_module {
  sc_in<bool> SC_NAMED(clk), SC_NAMED(rst_bar);
  msg_channel<word_t> SC_NAMED(put), SC_NAMED(head), SC_NAMED(out);
  edge_fifo<> q{"q"};
  dut u{"u"};
  const bool late;
  const unsigned fresh;
  unsigned starts=0, received=0;
  bool checked=false;

  SC_HAS_PROCESS(trial);
  trial(sc_module_name name,bool delay,unsigned byte)
      : sc_module(name), late(delay), fresh(byte) {
    q.clk(clk); q.rst_bar(rst_bar); q.put(put); q.get(head);
    u.clk(clk); u.rst_bar(rst_bar); u.in1(head); u.out(out);
    SC_THREAD(producer); sensitive << clk.pos(); reset_signal_is(rst_bar,false);
    SC_THREAD(receiver); sensitive << clk.pos(); reset_signal_is(rst_bar,false);
    SC_THREAD(monitor); sensitive << clk.pos();   // retain the history across reset
  }

  void producer() {
    put.reset_push(); wait();
    // This stimulus counter persists across reset and advances only on release.
    ++starts;
    if (starts==1) put.push(0x51);
    else {
      if (late) wait(5);
      put.push(fresh);
    }
    while (true) wait();
  }

  void receiver() {
    out.reset_pop(); wait();
    while (true) {
      const word_t v = out.pop();
      check(v==fresh, "unexpected receiver byte");
      ++received;
    }
  }

  void monitor() {
    while (!rst_bar.read()) wait();
    wait();
#ifdef __SYNTHESIS__
    const bool skid = false;
#else
    const bool skid = true;
#endif
    const unsigned admit=late ? 12 : 7;
    const unsigned take=late ? 13 : (skid ? 8 : 11);
    const unsigned returned=late ? 13 : (skid ? 10 : 11);
    unsigned admitted=0, reads=0, canceled=0, consumed=0, outputs=0;
    int prefetched=0;
    for (unsigned e=1; e<=18; ++e) {
      check(rst_bar.read()==(e<4 || e>5), "reset interval");
      check(fire(put)==(e==1 || e==admit), "input admission");
      check(fire(head)==((skid && e==2) || e==take), "FIFO-to-reader handshake");
      check(fire(out)==(e==returned+1), "output handshake");
      if (fire(put)) {
        check(put.dat.read()==(e==1 ? 0x51 : fresh), "input payload");
        ++admitted;
      }
      if (fire(head)) {
        check(head.dat.read()==(e==2 ? 0x51 : fresh), "wrong FIFO head");
        ++reads; ++prefetched;
      }
      if (fire(out)) {
        check(out.dat.read()==fresh, "stale output");
        ++outputs;
      }
      if (e==4) {
        check(q.used.read()==unsigned(!skid) && prefetched==int(skid),
              "old word location on RESET entry");
        canceled = q.used.read() + prefetched;
        prefetched = 0;
      }
      const bool was_done=u.done.read();
      wait(100,SC_PS);
      if (!was_done && u.done.read()) { ++consumed; --prefetched; }
      check(u.called.read()==(e>=10), "caller restart edge");
      check(u.done.read()==(e>=returned), "early or late Pop return");
      check(u.value.read()==(e>=returned ? fresh : 0), "reader byte");
      check(prefetched>=0 && prefetched<=int(skid), "reader inventory");
      check(admitted==canceled+consumed+q.used.read()+prefetched, "word accounting");
      wait();
    }
    check(starts==2 && canceled==1 && admitted==2 && reads==1+unsigned(skid)
          && consumed==1 && outputs==1 && received==1, "history counts");
    std::cout << name() << "   RESET discards one from " << (skid ? "reader" : "FIFO")
              << "   new admission=" << admit << " head=" << take << " Pop=" << returned
              << " output=" << returned+1 << " byte=" << fresh << "\n";
    checked=true;
  }

  void trace(sc_trace_file *tf) {
    const std::string p=std::string(name())+".";
    trace_bus(tf,put,p+"put"); trace_bus(tf,head,p+"head"); trace_bus(tf,out,p+"out");
    sc_trace(tf,q.used,p+"used"); sc_trace(tf,u.called,p+"called");
    sc_trace(tf,u.done,p+"done"); sc_trace(tf,u.value,p+"value");
  }
};

int sc_main(int argc,char **argv) {
  simulation sim(argc,argv);
  trial early("early",false,0x62), late("late",true,0x62), equal("equal",true,0x51);
  sim.bind(early); sim.bind(late); sim.bind(equal);
  sim.start(); sc_start(4,SC_NS);       // 9.5 ns, after edge 3
  sim.rst_bar=false; sc_start(2,SC_NS); // RESET on edge 4, hold on 5
  sim.rst_bar=true; sc_start(15,SC_NS); // release on edge 6
  return sim.result(early.checked && late.checked && equal.checked);
}
