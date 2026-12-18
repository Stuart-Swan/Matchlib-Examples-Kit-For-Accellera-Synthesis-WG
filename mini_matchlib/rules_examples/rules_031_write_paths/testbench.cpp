#include "dut.h"
#include "../rules_common/sim.h"

struct Top : sc_module {
  sc_in<bool> SC_NAMED(clk), SC_NAMED(rst_bar);
  sc_signal<bool> SC_NAMED(go);
  dut a{"source",original}, b{"rewrite",split}, c{"moved",late}, d{"repeated",duplicate};
  const bool true_first;
  bool checked=false;

  SC_HAS_PROCESS(Top);
  Top(sc_module_name name,bool first) : sc_module(name), true_first(first) {
    for (dut *m : {&a,&b,&c,&d}) {
      m->clk(clk); m->rst_bar(rst_bar); m->go(go);
    }
    SC_THREAD(stimulus);
    sensitive << clk.pos();
    reset_signal_is(rst_bar,false);
    SC_THREAD(monitor);
    sensitive << clk.pos();
    reset_signal_is(rst_bar,false);
  }

  void stimulus() {
    go=false;
    wait();
    go=true_first;
    wait();                       // Change immediately after the first WAIT 1.
    go=!true_first;
  }

  void monitor() {
    wait(); wait();
    // Columns are WAIT site, Write strobe, established output, current local.
    const int tf[][4]={{1,0,0,21},{3,1,21,31},{1,0,21,31},{2,1,31,31},{3,0,31,31}};
    const int ft[][4]={{1,0,0,21},{2,1,21,21},{3,0,21,21},{1,0,21,21},{3,1,21,31}};
    unsigned writes=0, late_errors=0, duplicate_errors=0;
    for (int t=1; t<=6; ++t) {
      if (t==6) {
        for (dut *m : {&a,&b,&c,&d}) check(!m->site.read() && !m->wrote,"extra anchor");
        break;
      }
      const int *r=true_first ? tf[t-1] : ft[t-1];
      for (dut *m : {&a,&b,&c,&d}) {
        check(m->site.read()==unsigned(r[0]) && m->local.read().to_int()==r[3],"path or local");
        const bool match=m->wrote.read()==bool(r[1]) && m->o1.read().to_int()==r[2];
        if (m==&c) late_errors |= unsigned(!match) << (t-1);
        else if (m==&d) duplicate_errors |= unsigned(!match) << (t-1);
        else check(match,"wrong Write occurrence or value");
      }
      if (a.site.read()==1) check(go.read()==(t==1 ? true_first : !true_first),"go at WAIT 1");
      if (a.wrote) ++writes;
      std::cout << name() << "  edge " << t << "  WAIT " << a.site
                << "  Write=" << a.wrote << "  o1=" << a.o1 << "  local=" << a.local << "\n";
      wait();
    }
    // Moving the statement misses WAIT 2 and creates a spurious Write at
    // WAIT 3 on the false path. On the true path it captures 31 too soon.
    // When true comes first, that wrong value persists to the next WAIT 1.
    // Bit 0 names edge 1. Check precisely where the two traces differ.
    check(writes==2 && late_errors==(true_first ? 0x1eu : 0x16u) &&
          duplicate_errors==(true_first ? 0x10u : 0x04u), "wrong fault signature");
    std::cout << name() << "  both faulty placements rejected\n";
    checked=true;
  }

  void trace(sc_trace_file *tf) {
    const std::string p=std::string(name())+".";
    sc_trace(tf,go,p+"go");
    for (dut *m : {&a,&b,&c,&d}) {
      const std::string q=p+m->basename()+".";
      sc_trace(tf,m->site,q+"site"); sc_trace(tf,m->wrote,q+"wrote");
      sc_trace(tf,m->o1,q+"o1"); sc_trace(tf,m->local,q+"local");
    }
  }
};

int sc_main(int argc,char **argv) {
  simulation sim(argc,argv);
  Top a("true_false",true), b("false_true",false);
  sim.bind(a); sim.bind(b);
  sim.start(); sc_start(10,SC_NS);
  return sim.result(a.checked && b.checked);
}
