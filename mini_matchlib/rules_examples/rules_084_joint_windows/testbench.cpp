#include "dut.h"
#include "../rules_common/sim.h"

struct Top : sc_module {
  sc_in<bool> SC_NAMED(clk), SC_NAMED(rst_bar);
  sc_signal<bool> SC_NAMED(launch), SC_NAMED(left), SC_NAMED(right);
  msg_channel<word_t> SC_NAMED(pa), SC_NAMED(pb), SC_NAMED(a), SC_NAMED(b);
  msg_channel<pair_t> SC_NAMED(out);
  edge_fifo<> qa{"qa"}, qb{"qb"};
  dut u{"u"};
  unsigned received = 0;
  bool checked = false;

  SC_CTOR(Top) {
    qa.clk(clk); qa.rst_bar(rst_bar); qa.put(pa); qa.get(a);
    qb.clk(clk); qb.rst_bar(rst_bar); qb.put(pb); qb.get(b);
    u.clk(clk); u.rst_bar(rst_bar); u.launch(launch); u.left(left); u.right(right);
    u.a(a); u.b(b); u.out(out);
#ifndef __SYNTHESIS__
    pa.disable_spawn_out(); pb.disable_spawn_out();
#endif
    SC_THREAD(stim); sensitive << clk.pos(); reset_signal_is(rst_bar,false);
    SC_THREAD(sink); sensitive << clk.pos(); reset_signal_is(rst_bar,false);
    SC_THREAD(monitor); sensitive << clk.pos(); reset_signal_is(rst_bar,false);
  }

  void stim() {
    pa.vld = false; pb.vld = false; pa.dat = 0; pb.dat = 0;
    launch = false; left = false; right = false;
    wait();
    for (unsigned word=0; word<256; ++word) {
      // A setup edge, four independent permission samples, then
      // guaranteed joint service for any pair still pending.
      launch = true; pa.vld = true; pb.vld = true;
      pa.dat = word; pb.dat = 255-word;
      wait();
      launch = false; pa.vld = false; pb.vld = false;
      for (unsigned i=0; i<4; ++i) {
        left = (word>>(4+i))&1; right = (word>>i)&1;
        wait();
      }
      left = true; right = true;
      wait();
      left = false; right = false;
    }
  }

  void sink() {
    out.reset_pop(); wait();
    for (unsigned k=0; k<256; ++k) {
      const pair_t got = out.pop();
      check(got.to_uint()==(k<<8)+255-k, "consumer order or data");
      ++received;
    }
  }

  void monitor() {
    wait(); wait();
    unsigned hist[6]={}, separate=0, pairs=0, pushes=0;
    bool due=false;
    for (unsigned e=1; e<=1538; ++e) {
      const unsigned k=(e-1)/6, t=(e-1)%6;
      const bool active = k<256;
      const bool start = active && t==0;
      const unsigned l=k/16, r=k%16;
      const unsigned common = l&r;
      unsigned first=1;
      while (first<=4 && !(common & (1u<<(first-1)))) ++first;
      const bool pending = active && t>0 && t<=first;
      const bool retire = active && t==first;
      const unsigned bit = t>0 && t<5 ? 1u<<(t-1) : 0;
      check(launch.read()==start && left.read()==(active && (t==5 || (bit&l))) &&
            right.read()==(active && (t==5 || (bit&r))), "permission schedule");
      check(fire(pa)==start && fire(pb)==start, "setup admission");
      check(u.pending.read()==pending, "request lifetime");
      check(a.vld.read()==pending && b.vld.read()==pending, "missing matching head");
      if (pending) check(a.dat.read()==k && b.dat.read()==255-k, "old head changed");
      check(fire(a)==fire(b) && fire(a)==retire, "partial, skipped or repeated pair");
      check(u.guard.read()==(left.read() && right.read()), "joint guard");
      check(fire(out)==due, "result edge");
      if (due) {
        check(out.dat.read().to_uint()==(pushes<<8)+255-pushes, "mixed ordinals");
        ++pushes;
      }
      if (retire) {
        ++hist[t]; ++pairs;
        if (l && r && t==5) ++separate;
      }
      due = retire;
      wait(100,SC_PS);
      const bool full = active && t<first;
      check(qa.used.read()==unsigned(full) && qb.used.read()==unsigned(full), "lost inventory");
      wait();
    }
    check(hist[1]==64 && hist[2]==48 && hist[3]==36 && hist[4]==27 && hist[5]==81,
          "first common opportunity distribution");
    check(separate==50 && pairs==256 && pushes==pairs && received==pairs, "coverage or drain");
    std::cout << "256 masks   within window=" << pairs-hist[5] << " recovery=" << hist[5]
              << " first grant counts=" << hist[1] << "," << hist[2] << "," << hist[3] << "," << hist[4]
              << " disjoint nonempty=" << separate << " results=" << received << "\n";
    checked = true;
  }

  void trace(sc_trace_file *tf) {
    trace_bus(tf,pa,"pa"); trace_bus(tf,pb,"pb"); trace_bus(tf,a,"a");
    trace_bus(tf,b,"b"); trace_bus(tf,out,"out");
    sc_trace(tf,left,"left"); sc_trace(tf,right,"right");
    sc_trace(tf,u.pending,"pending"); sc_trace(tf,u.guard,"guard");
    sc_trace(tf,launch,"launch");
  }
};

int sc_main(int argc,char **argv) {
  simulation sim(argc,argv);
  Top top("top"); sim.bind(top); sim.start(); sc_start(1545,SC_NS);
  return sim.result(top.checked);
}
