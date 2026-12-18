#include "dut.h"
#include "../rules_common/sim.h"

const unsigned xs[] = {250,1,255,14,40,250};
const unsigned ys[] = {9,2,3,90,2,9};
const unsigned sums[] = {3,3,2,104,42,3};

struct Top : sc_module {
  sc_in<bool> SC_NAMED(clk), SC_NAMED(rst_bar);
  msg_channel<word_t> SC_NAMED(pa), SC_NAMED(pb), SC_NAMED(ha), SC_NAMED(hb);
  msg_channel<word_t> SC_NAMED(a), SC_NAMED(b), SC_NAMED(out);
  edge_fifo<2> qa{"qa"}, qb{"qb"};
  stages<1> sa{"sa"}, sb{"sb"};
  dut u{"u"};
  const bool stall;
  bool checked = false;

  SC_HAS_PROCESS(Top);
  Top(sc_module_name name,bool delay) : sc_module(name),stall(delay) {
    qa.clk(clk); qa.rst_bar(rst_bar); qa.put(pa); qa.get(ha);
    qb.clk(clk); qb.rst_bar(rst_bar); qb.put(pb); qb.get(hb);
    sa.clk(clk); sa.rst_bar(rst_bar); sa.head(ha); sa.tail(a);
    sb.clk(clk); sb.rst_bar(rst_bar); sb.head(hb); sb.tail(b);
    u.clk(clk); u.rst_bar(rst_bar); u.a(a); u.b(b); u.out(out);
#ifndef __SYNTHESIS__
    out.disable_spawn_in();
#endif
    SC_THREAD(send_a); sensitive << clk.pos(); reset_signal_is(rst_bar,false);
    SC_THREAD(send_b); sensitive << clk.pos(); reset_signal_is(rst_bar,false);
    SC_THREAD(sink); sensitive << clk.pos(); reset_signal_is(rst_bar,false);
    SC_THREAD(monitor); sensitive << clk.pos(); reset_signal_is(rst_bar,false);
  }

  void send_a() { pa.reset_push(); wait(); for (auto x : xs) pa.push(x); }
  void send_b() { pb.reset_push(); wait(); for (auto y : ys) pb.push(y); }
  void sink() {
    out.rdy = false; wait();
    if (stall) wait(6);
    out.rdy = true;
  }

  void monitor() {
#ifdef __SYNTHESIS__
    const unsigned pairs[][6] = {{3,5,7,9,11,13},{3,8,10,12,14,16}};
    const unsigned sends[][6] = {{4,6,8,10,12,14},{7,9,11,13,15,17}};
#else
    const unsigned pairs[][6] = {{3,4,5,6,7,8},{3,4,8,9,10,11}};
    const unsigned sends[][6] = {{4,5,6,7,8,9},{7,8,9,10,11,12}};
#endif
    unsigned p=0, d=0, na=0, nb=0;
    wait(); wait();
    for (unsigned e=1; e<=19; ++e) {
      const bool take = fire(a), give = fire(out);
      check(take==fire(b), "partial pair");
      check(take==(p<6 && e==pairs[stall][p]), "pair edge");
      check(give==(d<6 && e==sends[stall][d]), "output edge");
      const bool reserved = e<=3 || take;
      check(u.request.read()==(reserved ? p+1 : 0u), "reservation window");
      if (reserved) check(!u.owner[p%2].read(), "reserved a live slot");
      check(u.next_out.read()==d && out.vld.read()==(p>d), "wrong result head");
      if (out.vld.read()) {
        check(d<6 && u.owner[d%2].read()==d+1 && out.dat.read()==sums[d],
              "output owner or payload changed");
      }
      if (take) {
        check(p<6 && p<na && p<nb && a.dat.read()==xs[p] && b.dat.read()==ys[p],
              "wrong atomic return packet");
        if (give) check(p%2!=d%2, "same slot released and filled");
        ++p;
      }
      d += give;
      if (fire(pa)) { check(na<6 && pa.dat.read()==xs[na], "A input"); ++na; }
      if (fire(pb)) { check(nb<6 && pb.dat.read()==ys[nb], "B input"); ++nb; }
      wait(100,SC_PS);
      check(p>=d && p<=d+2, "slot capacity");
      for (unsigned s=0; s<2; ++s) {
        unsigned key=0;
        for (unsigned j=d; j<p; ++j) if (j%2==s) key=j+1;
        check(u.owner[s].read()==key, "slot ownership");
        if (key && key<=6) check(u.data[s].read()==sums[key-1], "stored result");
      }
      check(qa.used.read()+unsigned(sa.full[0].read())==na-p, "A inventory");
      check(qb.used.read()+unsigned(sb.full[0].read())==nb-p, "B inventory");
      wait();
    }
    check(p==6 && d==6 && na==6 && nb==6, "incomplete stream");
    std::cout << name() << "   pairs=" << p << " last pair=" << pairs[stall][5]
              << " last Push=" << sends[stall][5] << "\n";
    checked = true;
  }

  void trace(sc_trace_file *tf) {
    const std::string p=std::string(name())+".";
    trace_bus(tf,pa,p+"pa"); trace_bus(tf,pb,p+"pb");
    trace_bus(tf,a,p+"a"); trace_bus(tf,b,p+"b"); trace_bus(tf,out,p+"out");
    sc_trace(tf,u.request,p+"request"); sc_trace(tf,u.next_out,p+"next_out");
    sc_trace(tf,u.owner[0],p+"owner0"); sc_trace(tf,u.owner[1],p+"owner1");
    sc_trace(tf,u.data[0],p+"u0"); sc_trace(tf,u.data[1],p+"u1");
  }
};

int sc_main(int argc,char **argv) {
  simulation sim(argc,argv);
  Top a("flow",false), b("held",true);
  sim.bind(a); sim.bind(b); sim.start(); sc_start(25,SC_NS);
  return sim.result(a.checked && b.checked);
}
