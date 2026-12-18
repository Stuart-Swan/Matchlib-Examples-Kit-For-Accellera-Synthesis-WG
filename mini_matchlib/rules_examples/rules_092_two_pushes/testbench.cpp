#include "dut.h"
#include "../rules_common/sim.h"
#include <array>

struct run_case : sc_module {
  sc_in<bool> SC_NAMED(clk), SC_NAMED(rst_bar);
  msg_channel<word_t> SC_NAMED(a), SC_NAMED(b), SC_NAMED(x), SC_NAMED(y);
  edge_fifo<> f{"f"}, g{"g"};
  sc_signal<unsigned> SC_NAMED(facts);
  dut u;
  unsigned rx=0,ry=0;
  std::array<unsigned,4> value{}, time{};
  bool checked=false;

  SC_HAS_PROCESS(run_case);
  run_case(sc_module_name name,schedule m) : sc_module(name),u("u",m) {
    u.clk(clk); u.rst_bar(rst_bar); u.a(a); u.b(b);
    f.clk(clk); f.rst_bar(rst_bar); f.put(a); f.get(x);
    g.clk(clk); g.rst_bar(rst_bar); g.put(b); g.get(y);
    SC_THREAD(read_a); sensitive << clk.pos(); reset_signal_is(rst_bar,false);
    SC_THREAD(read_b); sensitive << clk.pos(); reset_signal_is(rst_bar,false);
    SC_THREAD(monitor); sensitive << clk.pos(); reset_signal_is(rst_bar,false);
  }
  void read_a() { x.reset_pop(); wait(); rx=x.pop().to_uint(); }
  void read_b() { y.reset_pop(); wait(); ry=y.pop().to_uint(); }

  void monitor() {
    facts=0; wait(); wait();
    bool split=u.mode==serial;
#ifdef __SYNTHESIS__
    if (u.mode==ordinary) split=true;
#endif
    const unsigned second=split ? 2 : 1;
    const unsigned cycles[]={1,second,2,second+1};
    msg_channel<word_t>* bus[]={&a,&b,&x,&y};
    unsigned mask=0;
    for (unsigned e=1;e<=6;++e) {
      check(a.rdy.read()==(f.used.read()==0) && b.rdy.read()==(g.used.read()==0),
            "ready from own entry occupancy");
      for (unsigned i=0;i<4;++i) {
        const bool transfer=fire(*bus[i]);
        check(transfer==(e==cycles[i]), "transfer schedule");
        if (transfer) {
          check(!time[i], "duplicate endpoint occurrence");
          time[i]=e; value[i]=bus[i]->dat.read().to_uint();
          mask|=1u<<i;
        }
      }
      facts=mask;
      wait(100,SC_PS);
      check(f.used.read()==unsigned(e==1) && g.used.read()==unsigned(e==second), "inventory");
      wait();
    }
    check(mask==15 && value[0]==17 && rx==value[0] && ry==value[1] &&
          value[2]==rx && value[3]==ry, "delivery record");
    std::cout << name() << "   admissions=" << time[0] << "," << time[1]
              << " deliveries=" << time[2] << "," << time[3] << " bytes=" << rx << "," << ry << "\n";
    checked=true;
  }

  void trace(sc_trace_file *tf) {
    const std::string p=std::string(name())+".";
    trace_bus(tf,a,p+"a"); trace_bus(tf,b,p+"b"); trace_bus(tf,x,p+"x"); trace_bus(tf,y,p+"y");
    sc_trace(tf,facts,p+"facts"); sc_trace(tf,f.used,p+"left"); sc_trace(tf,g.used,p+"right");
  }
};

// One occurrence on each endpoint. Compare only facts already present
// on both sides of a cut. Absent facts still need progress evidence.
unsigned conflicts(const run_case& a,const run_case& b,unsigned edge) {
  unsigned diff=0;
  for (unsigned i=0;i<4;++i)
    if (a.time[i] && b.time[i] && a.time[i]<=edge && b.time[i]<=edge && a.value[i]!=b.value[i])
      diff|=1u<<i;
  return diff;
}

int sc_main(int argc,char **argv) {
  simulation sim(argc,argv);
  run_case w("witness",serial), m("match",eager), lib("library",ordinary), bad("bad",wrong_value);
  sim.bind(w); sim.bind(m); sim.bind(lib); sim.bind(bad);
  sim.start(); sc_start(10,SC_NS);
  check(w.time!=m.time && w.value==m.value && w.value==lib.value && w.value[1]==42,
        "timing distinguished from agreement");
  check(bad.time==m.time && bad.value[1]==43, "negative control");
  for (unsigned e=1;e<=4;++e) {
    check(!conflicts(w,m,e) && !conflicts(w,lib,e), "shared fact disagrees");
    check(conflicts(w,bad,e)==(e==1 ? 0u : e==2 ? 2u : 10u), "shared corruption");
  }
  check(conflicts(m,bad,1)==2, "same-edge match missed the wrong byte");
  return sim.result(w.checked && m.checked && lib.checked && bad.checked);
}
