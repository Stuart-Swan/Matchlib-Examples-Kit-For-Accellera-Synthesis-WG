#include "dut.h"
#include "../rules_common/sim.h"

// Evaluate the two completion descriptors in either order. No descriptor
// computes a drive from the result of another one. The incremental control
// deliberately reads whatever has been installed so far.
struct snapshot {
  bool writer;
  unsigned old, n, w0, w1;
  unsigned value() const { return !writer || !n ? old : (n==1 ? w0 : w1); }
};
struct effects {
  unsigned retained, captured, writers, readers;
  bool operator==(const effects& y) const {
    return retained==y.retained && captured==y.captured &&
           writers==y.writers && readers==y.readers;
  }
};

effects visit(const snapshot& s,bool reader_first,bool incremental=false) {
  const unsigned frozen=s.value();
  effects v={s.old,256,0,0};
  for (unsigned k=0;k<2;++k) {
    const bool read=(k==0)==reader_first;
    if (read) {
      v.captured=incremental ? v.retained : frozen;
      ++v.readers;
    } else if (s.writer) {
      v.retained=frozen;
      ++v.writers;
    }
  }
  return v;
}

struct Top : sc_module {
  sc_in<bool> SC_NAMED(clk), SC_NAMED(rst_bar);
  msg_channel<word_t> SC_NAMED(result);
  sc_signal<unsigned> SC_NAMED(wr), SC_NAMED(rw), SC_NAMED(incremental), SC_NAMED(retained);
  dut u;
  unsigned answer=256;
  bool checked=false;

  SC_HAS_PROCESS(Top);
  Top(sc_module_name name,unsigned old,drive d,unsigned value)
    : sc_module(name),u("u",old,d,value) {
    u.clk(clk); u.rst_bar(rst_bar); u.result(result);
    SC_THREAD(sink); sensitive << clk.pos(); reset_signal_is(rst_bar,false);
    SC_THREAD(monitor); sensitive << clk.pos(); reset_signal_is(rst_bar,false);
  }

  void sink() { result.reset_pop(); wait(); answer=result.pop().to_uint(); }

  void monitor() {
    wr=256; rw=256; incremental=256; retained=256;
    wait(); wait();                       // Before the edge-1 update
    const unsigned old=u.link.read().to_uint();
    check(old==u.prior && !fire(result),"previous retained value");
    wait();
    const snapshot s={u.due.read(),old,u.writes.read(),u.w0.read().to_uint(),u.w1.read().to_uint()};
    const unsigned count=u.plan==twice ? 2 : u.plan==single ? 1 : 0;
    const unsigned expected=count ? u.final_drive.to_uint() : old;
    check(s.writer==(u.plan!=absent) && s.n==count,"writer membership");
    if (count==2) check(s.w0==0x55 && s.w1==expected,"ordered Write list");
    const effects a=visit(s,false), b=visit(s,true);
    const effects c=visit(s,false,true), d=visit(s,true,true);
    const effects gold={expected,expected,unsigned(s.writer),1};
    check(a==b && b==gold,"descriptor permutation changed the snapshot or effects");
    check(c==gold && d.retained==expected && d.captured==old,"incremental control");
    check((c==d)==(old==expected),"sensitivity to visit order");
    check(!fire(result) && u.link.read()==expected,"physical sample on anchor edge");
    check(!u.reader_done.read() && !u.writer_done.read(),"premature completion");
    wr=a.captured; rw=b.captured; incremental=d.captured; retained=b.retained;
    wait(100,SC_PS);
    check(u.reader_done.read() && u.writer_done.read()==s.writer,"completion set");
    check(u.sample.read()==b.captured && u.link.read()==a.retained,"actual joint effects");
    for (unsigned e=3;e<=6;++e) {
      wait();
      check(fire(result)==(e==3),"one result transfer");
      if (fire(result)) check(result.dat.read()==expected,"reported sample");
      check(u.link.read()==expected,"retained sample changed");
    }
    check(answer==expected,"sink sample");
    std::cout << name() << " old=" << old << " writes=" << count << " WR=" << a.captured
              << " RW=" << b.captured << " retained=" << b.retained
              << " incremental RW=" << d.captured << "\n";
    checked=true;
  }

  void trace(sc_trace_file *tf) {
    const std::string p=std::string(name())+".";
    trace_bus(tf,result,p+"result");
    sc_trace(tf,u.link,p+"link"); sc_trace(tf,u.sample,p+"sample");
    sc_trace(tf,u.due,p+"due"); sc_trace(tf,u.writes,p+"writes");
    sc_trace(tf,u.w0,p+"w0"); sc_trace(tf,u.w1,p+"w1");
    sc_trace(tf,u.writer_done,p+"writer_done"); sc_trace(tf,u.reader_done,p+"reader_done");
    sc_trace(tf,wr,p+"wr"); sc_trace(tf,rw,p+"rw");
    sc_trace(tf,incremental,p+"incremental"); sc_trace(tf,retained,p+"retained");
  }
};

int sc_main(int argc,char **argv) {
  simulation sim(argc,argv);
  Top a("rise",0,single,15), b("fall",31,single,2), c("equal",7,single,7),
      d("absent",23,absent,99), e("empty",42,no_write,99), f("last",9,twice,27),
      g("restored",4,twice,4);
  Top *trials[]={&a,&b,&c,&d,&e,&f,&g};
  for (Top *t:trials) sim.bind(*t);
  sim.start(); sc_start(11,SC_NS);
  bool complete=true;
  for (Top *t:trials) complete=complete && t->checked;
  return sim.result(complete);
}
