#include "dut.h"
#include "../rules_common/sim.h"
#include <memory>

template<unsigned D>
struct Ring : sc_module {
  sc_in<bool> SC_NAMED(clk), SC_NAMED(rst_bar);
  sc_vector<msg_channel<word_t>> in{"in",2}, mid{"mid",2}, out{"out",2};
  station a,b;
  sc_vector<edge_fifo<D>> bank{"bank",2};
  std::unique_ptr<edge_fifo<1>> stage[2];
  const bool extra, api;
  bool checked=false, completed=false;

  SC_HAS_PROCESS(Ring);
  Ring(sc_module_name name,bool staged,bool native)
    : sc_module(name),a("a",16,native),b("b",32,native),
      extra(staged),api(native) {
    a.clk(clk); a.rst_bar(rst_bar); a.tx(in[0]); a.rx(out[1]);
    b.clk(clk); b.rst_bar(rst_bar); b.tx(in[1]); b.rx(out[0]);
    for (unsigned j=0;j<2;++j) {
      bank[j].clk(clk); bank[j].rst_bar(rst_bar); bank[j].put(in[j]);
      if (extra) {
        bank[j].get(mid[j]);
        stage[j].reset(new edge_fifo<1>(j ? "sb" : "sa"));
        stage[j]->clk(clk); stage[j]->rst_bar(rst_bar);
        stage[j]->put(mid[j]); stage[j]->get(out[j]);
      } else {
        bank[j].get(out[j]);
#ifndef __SYNTHESIS__
        mid[j].disable_spawn_in(); mid[j].disable_spawn_out();
#endif
      }
    }
    SC_THREAD(monitor); sensitive << clk.pos(); reset_signal_is(rst_bar,false);
  }

  void monitor() {
#ifdef __SYNTHESIS__
    const unsigned skid=0;
#else
    const unsigned skid=api;
#endif
    const unsigned capacity=D+unsigned(extra)+skid;
    const bool blocked=capacity<4;
    unsigned accepted[2]={}, moved[2]={}, delivered[2]={}, read[2]={};
    unsigned closed=0, last=0;
    wait(); wait();
    for (unsigned e=1;e<=26;++e) {
      bool fixed=true;
      for (unsigned j=0;j<2;++j) {
        const unsigned base=j ? 32 : 16;
        check(in[j].vld.read()==(accepted[j]<4),"sender offer");
        if (in[j].vld.read()) check(in[j].dat.read()==base+accepted[j],"held sender data");
        check(in[j].rdy.read()==(accepted[j]-moved[j]<D),"old ingress room");
        if (extra) {
          check(mid[j].vld.read()==(accepted[j]>moved[j]),"movement availability");
          check(mid[j].rdy.read()==(moved[j]==delivered[j]),"old stage room");
          if (fire(mid[j])) check(mid[j].dat.read()==base+moved[j],"stage order");
        }
        if (fire(out[j])) check(out[j].dat.read()==base+delivered[j],"delivery order");
        fixed &= in[j].vld.read() && !in[j].rdy.read() && out[j].vld.read() &&
                 !out[j].rdy.read() && (!extra || !fire(mid[j]));
        accepted[j]+=fire(in[j]);
        moved[j]+=extra ? fire(mid[j]) : fire(out[j]);
        delivered[j]+=fire(out[j]);
      }
      if (fixed) ++closed;
      if (e>=14) check(fixed==blocked,"tail is not the predicted state");
      wait(100,SC_PS);
      for (unsigned j=0;j<2;++j) {
        station& sender=j ? b : a;
        station& reader=j ? a : b;
        check(sender.sent.read()==accepted[j],"sender advanced before handshake");
        check(bank[j].used.read()==accepted[j]-moved[j],"ingress inventory");
        if (extra) check(stage[j]->used.read()==moved[j]-delivered[j],"stage inventory");
        const unsigned n=reader.reads.read();
        check(n>=read[j] && n<=read[j]+1 && n<=delivered[j],"read count");
        if (n>read[j]) {
          check(reader.sent.read()==4 && reader.last.read()==(j ? 32 : 16)+read[j],"receipt");
          last=e;
        }
        read[j]=n;
        check(delivered[j]-n<=skid,"unaccounted reader storage");
      }
      wait();
    }
    for (unsigned j=0;j<2;++j) {
      check(accepted[j]==(blocked ? capacity : 4u),"burst capacity");
      check(delivered[j]==(blocked ? skid : 4u) && read[j]==(blocked ? 0u : 4u),"final inventory");
    }
    check(blocked ? closed>=13 : !closed,"closed-wait classification");
    completed=read[0]==4 && read[1]==4;
    std::cout << name() << " capacity=" << capacity << " sends per side=" << accepted[0]
              << " last read=" << last << (completed ? " complete" : " closed wait") << "\n";
    checked=true;
  }

  void trace(sc_trace_file *tf) {
    for (unsigned j=0;j<2;++j) {
      const std::string p=std::string(name())+(j ? ".ba." : ".ab.");
      trace_bus(tf,in[j],p+"in"); trace_bus(tf,out[j],p+"out");
      sc_trace(tf,bank[j].used,p+"used");
      if (extra) { trace_bus(tf,mid[j],p+"mid"); sc_trace(tf,stage[j]->used,p+"staged"); }
      const station& reader=j ? a : b;
      sc_trace(tf,reader.reads,p+"reads"); sc_trace(tf,reader.last,p+"last");
    }
  }
};

template<unsigned D>
struct row {
  Ring<D> plain, staged, api, both;
  row(simulation& sim,const std::string& p)
    : plain((p+"_pins").c_str(),false,false), staged((p+"_stage").c_str(),true,false),
      api((p+"_api").c_str(),false,true), both((p+"_both").c_str(),true,true) {
    sim.bind(plain); sim.bind(staged); sim.bind(api); sim.bind(both);
  }
  bool checked() const { return plain.checked && staged.checked && api.checked && both.checked; }
  unsigned passes() const { return plain.completed+staged.completed+api.completed+both.completed; }
};

int sc_main(int argc,char **argv) {
  simulation sim(argc,argv);
  row<1> a(sim,"d1"); row<2> b(sim,"d2"); row<3> c(sim,"d3"); row<4> d(sim,"d4");
  sim.start(); sc_start(31,SC_NS);
  const unsigned count=a.passes()+b.passes()+c.passes()+d.passes();
#ifdef __SYNTHESIS__
  check(count==6,"serial sweep");
#else
  check(count==8,"default sweep");
#endif
  std::cout << "completed rings=" << count << "/16\n";
  return sim.result(a.checked() && b.checked() && c.checked() && d.checked());
}
