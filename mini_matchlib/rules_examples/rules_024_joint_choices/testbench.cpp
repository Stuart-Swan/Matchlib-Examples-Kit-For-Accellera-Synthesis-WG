#include "dut.h"
#include "../rules_common/sim.h"

struct Top : sc_module {
  sc_in<bool> SC_NAMED(clk), SC_NAMED(rst_bar);
  msg_channel<word_t> SC_NAMED(x), SC_NAMED(y), SC_NAMED(tags), SC_NAMED(readback);
  edge_fifo<2> SC_NAMED(fifo);
  dut model;
  unsigned history[2] = {};
  bool checked = false;

  SC_HAS_PROCESS(Top);
  Top(sc_module_name name,unsigned bits,bool negative)
      : sc_module(name), model("model",bits&2,bits&1,negative) {
    model.clk(clk); model.rst_bar(rst_bar); model.x(x); model.y(y); model.out1(tags);
    fifo.clk(clk); fifo.rst_bar(rst_bar); fifo.put(tags); fifo.get(readback);
#ifndef __SYNTHESIS__
    readback.disable_spawn_in();
#endif
    SC_THREAD(send_x); sensitive << clk.pos(); reset_signal_is(rst_bar,false);
    SC_THREAD(send_y); sensitive << clk.pos(); reset_signal_is(rst_bar,false);
    SC_THREAD(reader); sensitive << clk.pos(); reset_signal_is(rst_bar,false);
    SC_THREAD(monitor); sensitive << clk.pos(); reset_signal_is(rst_bar,false);
  }

  void send_x() { x.reset_push(); wait(); x.push(0x35); }
  void send_y() { y.reset_push(); wait(); y.push(0x26); }
  void reader() { readback.rdy = false; wait(); wait(7); readback.rdy = true; }

  void monitor() {
    wait();
    wait();
    for (int t=1; t<=10; ++t) {
      check(fire(x)==(t==1) && fire(y)==(t==1), "input timing changed");
      if (t==1) check(x.dat.read()==0x35 && y.dat.read()==0x26, "input mismatch");
      check(model.left.vld.read()==(t==3 || t==4) && model.right.vld.read()==(t==4),
            "completion offer lifetime");
      check(fire(model.left)==(t==4) && fire(model.right)==(t==4), "split completion join");
      if (t==2) check(model.xhi.read()==(model.u ? 48 : 0) &&
                      model.xlo.read()==(model.u ? 0 : 5), "wrong X permutation");
      if (t==3) check(model.yhi.read()==(model.v ? 32 : 0) &&
                      model.ylo.read()==(model.v ? 0 : 6), "wrong Y permutation");
      if (t==4) {
        check(model.left.dat.read()==model.u && model.right.dat.read()==model.v,
              "choice record changed");
        check(model.xlo.read()==5 && model.xhi.read()==48 &&
              model.ylo.read()==6 && model.yhi.read()==32, "private join state");
      }
      check(fire(tags)==(t==5 || t==6), "wrong output transfer");
      if (t==5 || t==6) history[t-5] = tags.dat.read().to_uint();
      check(fire(readback)==(t==8 || t==9), "wrong FIFO read");
      if (t==8 || t==9) check(readback.dat.read()==history[t-8], "FIFO order changed");
      wait();
    }
    checked = true;
  }

  void trace(sc_trace_file *tf) {
    const std::string p = std::string(name())+".";
    trace_bus(tf,x,p+"x"); trace_bus(tf,y,p+"y");
    trace_bus(tf,model.left,p+"left"); trace_bus(tf,model.right,p+"right");
    trace_bus(tf,tags,p+"tags"); trace_bus(tf,readback,p+"readback");
    sc_trace(tf,model.xlo,p+"xlo"); sc_trace(tf,model.xhi,p+"xhi");
    sc_trace(tf,model.ylo,p+"ylo"); sc_trace(tf,model.yhi,p+"yhi");
  }
};

// Compare all prefixes of the FIFO sequence by ordinal, including the
// empty cut. No other observations or raw cycle numbers enter this test.
int first_difference(const Top& trial,const Top& base) {
  for (int n=0; n<=2; ++n)
    for (int j=0; j<n; ++j) if (trial.history[j]!=base.history[j]) return n;
  return 0;
}

int sc_main(int argc,char **argv) {
  simulation sim(argc,argv);
  Top p0("p00",0,false), p1("p01",1,false), p2("p10",2,false), p3("p11",3,false);
  Top n0("n00",0,true), n1("n01",1,true), n2("n10",2,true), n3("n11",3,true);
  Top *trials[] = {&p0,&p1,&p2,&p3,&n0,&n1,&n2,&n3};
  for (auto t : trials) sim.bind(*t);
  sim.start();
  sc_start(14,SC_NS);
  bool complete = true;
  for (int i=0; i<8; ++i) {
    const Top& t = *trials[i];
    complete = complete && t.checked;
    const int diff = first_difference(t,i<4 ? p0 : n0);
    const bool reversed = i==7;
    check(t.history[0]==(reversed ? 0xa6u : 0x35u) &&
          t.history[1]==(reversed ? 0x35u : 0xa6u), "wrong tagged sequence");
    check(diff==int(reversed), "wrong joint optionality verdict");
    std::cout << t.name() << "   tags=" << (t.history[0]<128 ? 1 : 2)
              << "," << (t.history[1]<128 ? 1 : 2)
              << (diff ? "   mismatch from cut 1 (expected)\n" : "   matches 00\n");
  }
  return sim.result(complete);
}
