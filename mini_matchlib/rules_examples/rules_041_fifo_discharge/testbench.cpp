#include "dut.h"
#include "../rules_common/sim.h"
#include <memory>

// At zero capacity both endpoints bind to the very same rdy/vld/dat wires.
template<unsigned Depth>
struct Top : sc_module {
  sc_in<bool> SC_NAMED(clk), SC_NAMED(rst_bar);
  msg_channel<word_t> SC_NAMED(put);
  std::unique_ptr<msg_channel<word_t>> out;
  std::unique_ptr<edge_fifo<(Depth ? Depth : 1)>> q;
  dut ends;
  const int push, pop;
  bool checked=false;

  SC_HAS_PROCESS(Top);
  Top(sc_module_name name,bool fill,bool nb,int p,int d)
    : sc_module(name),ends("ends",fill,nb),push(p),pop(d) {
    ends.clk(clk); ends.rst_bar(rst_bar); ends.out(put);
    if (Depth) {
      out.reset(new msg_channel<word_t>("get"));
      q.reset(new edge_fifo<(Depth ? Depth : 1)>("q"));
      q->clk(clk); q->rst_bar(rst_bar); q->put(put); q->get(*out);
    }
    ends.in1(get());
    SC_THREAD(monitor);
    sensitive << clk.pos();
    reset_signal_is(rst_bar,false);
  }

  msg_channel<word_t>& get() { return out ? *out : put; }

  void monitor() {
    wait(); wait();
    unsigned occupancy=0;
    int p=0,d=0;
    for (int t=1; t<=5; ++t) {
      const bool filler=ends.fill && t==1;
      const bool hp=fire(put), hd=fire(get());
      check(put.vld.read()==(filler || t==2 || (t==3 && push==3)), "Push did not persist or stop");
      check(get().rdy.read()==(t==2 || (t==3 && pop==3)), "Pop did not persist or stop");
      if (put.vld) check(put.dat.read()==(filler ? 17 : 42),"unstable Push");
      if (q) {
        check(put.rdy.read()==(occupancy<Depth) && get().vld.read()==(occupancy!=0),"old space/head");
        check(q->used.read()==occupancy,"old inventory");
      } else check(hp==hd,"partial rendezvous");
      check(hp==(filler || t==push) && hd==(t==pop),"wrong transfer edge");
      if (hp && !filler) p=t;
      if (hd) {
        d=t;
        check(get().dat.read()==(ends.fill ? 17 : 42),"wrong Pop byte");
      }
      occupancy+=unsigned(hp); occupancy-=unsigned(hd);
      wait(100,SC_PS);
      if (q) {
        check(q->used.read()==occupancy,"new inventory");
        if (occupancy) check(q->data[0].read()==(t==1 ? 17 : 42),"wrong stored byte");
      }
      check(ends.p_done.read()==(t>=(push ? push : 2)) && ends.d_done.read()==(t>=(pop ? pop : 2)),
            "unexpected completion or decision");
      check(ends.p_ok.read()==bool(p) && ends.d_ok.read()==bool(d),"call result disagrees with pins");
      if (d) check(ends.result.read()==(ends.fill ? 17 : 42),"return data");
      wait();
    }
    std::cout << name() << "  target Push=" << p << "  Pop=" << d
              << " (0 absent)  final occupancy=" << occupancy << "\n";
    checked=true;
  }
  void trace(sc_trace_file *tf) {
    const std::string k=std::string(name())+".";
    trace_bus(tf,put,k+"put");
    if (out) { trace_bus(tf,*out,k+"get"); sc_trace(tf,q->used,k+"used"); }
    sc_trace(tf,ends.p_done,k+"p_done"); sc_trace(tf,ends.d_done,k+"d_done");
    sc_trace(tf,ends.p_ok,k+"p_ok"); sc_trace(tf,ends.d_ok,k+"d_ok");
    sc_trace(tf,ends.result,k+"result");
  }
};

int sc_main(int argc,char **argv) {
  simulation sim(argc,argv);
  Top<1> a("empty",false,false,2,3), b("full",true,false,3,2);
  Top<2> c("interior",true,false,2,2);
  Top<0> d("rendezvous",false,false,2,2);
  Top<1> e("empty_nb",false,true,2,0), f("full_nb",true,true,0,2);
  sim.bind(a); sim.bind(b); sim.bind(c); sim.bind(d); sim.bind(e); sim.bind(f);
  sim.start(); sc_start(9,SC_NS);
  return sim.result(a.checked && b.checked && c.checked && d.checked && e.checked && f.checked);
}
