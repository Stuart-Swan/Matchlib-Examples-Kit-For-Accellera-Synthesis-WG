#include "dut.h"
#include "../rules_common/sim.h"

struct Top : sc_module {
  sc_in<bool> SC_NAMED(clk), SC_NAMED(rst_bar);
  msg_channel<word_t> SC_NAMED(link);
  sc_signal<unsigned> SC_NAMED(pending), SC_NAMED(buffered), SC_NAMED(disposed);
  dut u;
  bool checked=false;

  SC_HAS_PROCESS(Top);
  Top(sc_module_name name,unsigned n,bool poll=false,unsigned next=99)
    : sc_module(name),u("u",n,poll,next) {
    u.clk(clk); u.rst_bar(rst_bar); u.tx(link); u.rx(link);
    SC_THREAD(monitor); sensitive << clk.pos();    // History survives reset.
  }

  void monitor() {
#ifdef __SYNTHESIS__
    const bool serial=true;
#else
    const bool serial=false;
#endif
    pending=0; buffered=0; disposed=0;
    while (!rst_bar.read()) wait();
    wait();
    unsigned writes=0, pins=0, reads=0, lost_tx=0, lost_rx=0, fresh_reads=0;
    for (unsigned e=1;e<=14;++e) {
      const bool reset=e==4 || e==5;
      check(rst_bar.read()!=reset,"reset alignment");
      const bool old=e<4, write=old ? e<=u.old_count : e==9;
      const bool read=old ? u.take_old && e==2 : e>=7 && e<=12;
      const bool push=write && (!serial || read);
      const bool pop=serial ? read && write : (old ? read && u.old_count>=1 : e==10);
      const bool cross=serial ? push : (old ? (e==2 && u.old_count) ||
                                           (e==3 && u.take_old && u.old_count==2) : e==10);
      if (e==4) {
        lost_tx=writes-pins; lost_rx=pins-reads;
        check(lost_tx==unsigned(!serial && u.old_count==2 && !u.take_old),"pending reset charge");
        check(lost_rx==unsigned(!serial && u.old_count!=0),"reader reset charge");
        disposed=lost_tx+lost_rx;
      }
      check(fire(link)==cross,"wire transfer");
      if (cross) {
        const unsigned expected=old ? (serial ? 50u : 47+e) : u.fresh;
        check(link.dat.read()==expected,"wire ordinal");
        ++pins;
      }
      if (e==3 && !serial && u.old_count==2 && !u.take_old)
        check(link.vld.read() && !link.rdy.read() && link.dat.read()==50,"second offer under stall");
      wait(100,SC_PS);
      check(u.write_status.read()==(write ? 1+unsigned(push) : 0),"write status");
      check(u.read_status.read()==(read ? 1+unsigned(pop) : 0),"read status");
      if (pop) {
        check(u.value.read()==(old ? (serial ? 50u : 49u) : u.fresh),"read byte");
        if (!old) ++fresh_reads;
      }
      writes+=push; reads+=pop;
      check(writes>=pins+lost_tx && pins>=reads+lost_rx,"negative inventory");
      const unsigned p=writes-pins-lost_tx, s=pins-reads-lost_rx;
      check(p<=unsigned(!serial) && s<=unsigned(!serial),"location capacity");
      if (e>=4 && e<=8) check(!p && !s,"cross-epoch residue");
      pending=p; buffered=s;
      wait();
    }
    check(writes==reads+lost_tx+lost_rx && fresh_reads==1,"end inventory");
    check(u.writer_starts==2 && u.reader_starts==2,"restart count");
    std::cout << name() << " reset pending=" << lost_tx << " skid=" << lost_rx
              << " fresh read edge=" << (serial ? 9 : 10) << " byte=" << u.fresh << "\n";
    checked=true;
  }

  void trace(sc_trace_file *tf) {
    const std::string p=std::string(name())+".";
    trace_bus(tf,link,p+"link");
    sc_trace(tf,u.write_status,p+"write_status"); sc_trace(tf,u.read_status,p+"read_status");
    sc_trace(tf,u.value,p+"value"); sc_trace(tf,pending,p+"pending");
    sc_trace(tf,buffered,p+"buffered"); sc_trace(tf,disposed,p+"disposed");
  }
};

int sc_main(int argc,char **argv) {
  simulation sim(argc,argv);
  Top a("empty",0), b("one",1), c("two",2), d("polled",2,true), e("repeat",2,false,49);
  sim.bind(a); sim.bind(b); sim.bind(c); sim.bind(d); sim.bind(e);
  sim.start(); sc_start(4,SC_NS);
  sim.rst_bar=false; sc_start(2,SC_NS);
  sim.rst_bar=true; sc_start(14,SC_NS);
  return sim.result(a.checked && b.checked && c.checked && d.checked && e.checked);
}
