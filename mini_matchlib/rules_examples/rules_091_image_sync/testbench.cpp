#include "dut.h"
#include "../rules_common/sim.h"

struct config { unsigned rows, cols, wx, wy, limit; };
const config images[]={{0,0,0,0,0},{1,3,1,4,5},{0,2,9,9,0},{2,1,4,1,4}};
const unsigned xs[]={9,12,1,9,16}, ys[]={4,7,2,4,0};

struct Top : sc_module {
  sc_in<bool> SC_NAMED(clk), SC_NAMED(rst_bar);
  sc_signal<word_t> SC_NAMED(rows), SC_NAMED(cols), SC_NAMED(wx), SC_NAMED(wy), SC_NAMED(limit);
  sync_channel<> SC_NAMED(cfg);
  msg_channel<word_t> SC_NAMED(x), SC_NAMED(y);
  msg_channel<sc_uint<16>> SC_NAMED(out);
  dut u{"u"};
  const bool stall;
  bool checked=false;

  SC_HAS_PROCESS(Top);
  Top(sc_module_name name,bool slow) : sc_module(name),stall(slow) {
    u.clk(clk); u.rst_bar(rst_bar); u.frame(cfg);
    u.rows(rows); u.cols(cols); u.wx(wx); u.wy(wy); u.limit(limit);
    u.x(x); u.y(y); u.out(out);
#ifndef __SYNTHESIS__
    x.disable_spawn_out(); y.disable_spawn_out(); out.disable_spawn_in();
#endif
    SC_THREAD(controller); sensitive << clk.pos(); reset_signal_is(rst_bar,false);
    SC_THREAD(samples); sensitive << clk.pos(); reset_signal_is(rst_bar,false);
    SC_THREAD(sink); sensitive << clk.pos(); reset_signal_is(rst_bar,false);
    SC_THREAD(monitor); sensitive << clk.pos(); reset_signal_is(rst_bar,false);
  }

  void controller() {
    cfg.reset_push(); rows=0; cols=0; wx=0; wy=0; limit=0; wait();
    for (unsigned i=1;i<=3;++i) {
      do { wait(); } while (!cfg.rdy.read());
      const config v=images[i];
      rows=v.rows; cols=v.cols; wx=v.wx; wy=v.wy; limit=v.limit;
      cfg.sync_write();
    }
  }

  void samples() {
    x.vld=false; y.vld=false; x.dat=0; y.dat=0; wait();
    for (unsigned i=0;i<5;++i) {
      x.dat=xs[i]; y.dat=ys[i]; x.vld=true; y.vld=true;
      do { wait(); } while (!(x.rdy.read() && y.rdy.read()));
    }
    x.vld=false; y.vld=false;
  }
  void sink() {
    out.rdy=false; wait();
    if (stall) wait(6);
    out.rdy=true;
  }

  void monitor() {
    const unsigned d=stall ? 2 : 0;
    const unsigned barriers[]={2,8+d,10+d}, pixels[]={3,4,6+d,11+d,13+d};
    const unsigned roots[]={5,6,3,6,8}, sends[]={5+d,12+d,14+d};
    const unsigned results[]={6,6,8};
    unsigned f=0,k=0,n=0;
    wait(); wait();
    for (unsigned e=1;e<=19;++e) {
      const bool sync=f<3 && e==barriers[f];
      const bool ready=f<3 && e+1>=barriers[f];
      const bool take=k<5 && e==pixels[k];
      const bool give=n<3 && e==sends[n];
      check(cfg.vld.read()==sync && cfg.rdy.read()==ready, "sync timing");
      if (ready) check(!x.rdy.read() && !y.rdy.read(), "premature admission");
      if (sync) ++f;
      const config v=images[f];
      check(rows.read()==v.rows && cols.read()==v.cols && wx.read()==v.wx &&
            wy.read()==v.wy && limit.read()==v.limit, "vector change outside sync");
      check(x.vld.read()==(k<5) && y.vld.read()==(k<5), "missing offers");
      if (k<5) check(x.dat.read()==xs[k] && y.dat.read()==ys[k], "held pixel");
      check(fire(x)==take && fire(y)==take, "partial or mistimed pixel");
      if (take) { check(f==(k<3 ? 1u : 3u), "wrong frame"); ++k; }
      check(out.vld.read()==(give || (e>=5 && e<5+d)), "result persistence");
      if (out.vld.read()) check(n<3 && out.dat.read()==results[n], "thresholded result");
      check(fire(out)==give, "output timing");
      if (give) ++n;
      wait(100,SC_PS);
      check(u.epoch.read()==f && u.root.read()==(k ? roots[k-1] : 0), "epoch or square root");
      wait();
    }
    check(f==3 && k==5 && n==3, "stream counts");
    std::cout << name() << "   frame syncs=2," << barriers[1] << "," << barriers[2]
              << " pixels=" << k << " results=6,6,8 last=" << sends[2] << "\n";
    checked=true;
  }

  void trace(sc_trace_file *tf) {
    const std::string p=std::string(name())+".";
    trace_bus(tf,x,p+"x"); trace_bus(tf,y,p+"y"); trace_bus(tf,out,p+"out");
    sc_trace(tf,cfg.vld,p+"valid"); sc_trace(tf,cfg.rdy,p+"ready");
    sc_trace(tf,rows,p+"rows"); sc_trace(tf,cols,p+"cols");
    sc_trace(tf,wx,p+"wx"); sc_trace(tf,wy,p+"wy"); sc_trace(tf,limit,p+"limit");
    sc_trace(tf,u.epoch,p+"epoch"); sc_trace(tf,u.root,p+"root");
  }
};

int sc_main(int argc,char **argv) {
  simulation sim(argc,argv);
  Top a("flow",false), b("held",true);
  sim.bind(a); sim.bind(b); sim.start(); sc_start(24,SC_NS);
  return sim.result(a.checked && b.checked);
}
