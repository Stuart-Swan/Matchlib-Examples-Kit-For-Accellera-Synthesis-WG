#include "dut.h"
#include "../rules_common/sim.h"

struct Top : sc_module {
  sc_in<bool> SC_NAMED(clk), SC_NAMED(rst_bar);
  msg_channel<word_t> SC_NAMED(put), SC_NAMED(a), SC_NAMED(b);
  msg_channel<pair_t> SC_NAMED(result);
  sc_signal<bool> SC_NAMED(guard), SC_NAMED(extension);
  edge_fifo<> fa{"fa"};
  dut u;
  const unsigned arrival, opens;
  unsigned answer=0;
  bool checked=false;

  SC_HAS_PROCESS(Top);
  Top(sc_module_name name,unsigned first,unsigned gate,bool direct=false)
    : sc_module(name),u("u",direct),arrival(first),opens(gate) {
    fa.clk(clk); fa.rst_bar(rst_bar); fa.put(put); fa.get(a);
    u.clk(clk); u.rst_bar(rst_bar); u.a(a); u.b(b); u.guard(guard); u.result(result);
    SC_THREAD(producer); sensitive << clk.pos(); reset_signal_is(rst_bar,false);
    SC_THREAD(peer); sensitive << clk.pos(); reset_signal_is(rst_bar,false);
    SC_THREAD(controller); sensitive << clk.pos(); reset_signal_is(rst_bar,false);
    SC_THREAD(consumer); sensitive << clk.pos(); reset_signal_is(rst_bar,false);
    SC_THREAD(monitor); sensitive << clk.pos(); reset_signal_is(rst_bar,false);
  }

  void producer() { put.reset_push(); wait(); put.push(0x12); }
  void peer() {
    b.reset_push(); wait();
    if (arrival>1) wait(arrival-1);
    b.push(0x34);
  }
  void controller() {
    guard=false; wait();
    if (opens>1) wait(opens-1);
    guard=true;
  }
  void consumer() { result.reset_pop(); wait(); answer=result.pop().to_uint(); }

  void monitor() {
    extension=false;
    wait(); wait();
    const unsigned earliest=u.bypass ? 2 : 3;
    const unsigned retire=std::max(earliest,std::max(arrival,opens));
    unsigned inventory=0, reads=0, groups=0;
    for (unsigned e=1;e<=8;++e) {
      check(fire(put)==(e==1) && fire(a)==(e==2),"FIFO ingress and old-head read");
      check(u.pending.read()==(e<=retire),"both logical Pops stay pending");
      check(b.vld.read()==(arrival<=e && e<=retire),"rendezvous offer lifetime");
      if (b.vld.read()) check(b.dat.read()==0x34,"peer changed data");
      check(guard.read()==(e>=opens),"guard schedule");
      check(fire(b)==(e==retire) && u.joint.read()==fire(b),"rendezvous split from group");
      if (fire(put)) ++inventory;
      if (fire(a)) { ++reads; check(a.dat.read()==0x12,"wrong A"); }
      if (u.joint.read()) {
        check(inventory==1 && guard.read() && (u.held.read()!=fire(a)),"missing A or guard");
        if (!u.held.read()) extension=true;   // Use pre-edge ownership, even on a read.
        ++groups; --inventory;
      }
      check(fire(result)==(e==retire+1),"result edge");
      if (fire(result)) check(result.dat.read()==0x1234,"pair order");
      wait(100,SC_PS);
      check(u.held.read()==(e>=2 && e<retire),"slot lifetime");
      if (u.held.read()) check(u.slot.read()==0x12,"corrupt retained A");
      check(fa.used.read()+unsigned(u.held.read())==inventory,"A lost or counted twice");
      wait();
    }
    check(extension.read()==(retire==2),"mixed-profile classification");
    check(groups==1 && reads==1 && answer==0x1234 && inventory==0,"final accounting");
    std::cout << name() << " A read=2 joint=" << retire << " pair=" << answer
              << (extension.read() ? " requires extension" : " prior capture") << "\n";
    checked=true;
  }

  void trace(sc_trace_file *tf) {
    const std::string p=std::string(name())+".";
    trace_bus(tf,put,p+"put"); trace_bus(tf,a,p+"a"); trace_bus(tf,b,p+"b");
    trace_bus(tf,result,p+"result");
    sc_trace(tf,guard,p+"guard"); sc_trace(tf,fa.used,p+"used");
    sc_trace(tf,u.held,p+"held"); sc_trace(tf,u.slot,p+"slot");
    sc_trace(tf,u.pending,p+"pending"); sc_trace(tf,u.joint,p+"joint");
    sc_trace(tf,extension,p+"extension");
  }
};

int sc_main(int argc,char **argv) {
  simulation sim(argc,argv);
  Top a("early",1,1), b("late",5,1), c("guarded",1,6), d("coincident",1,1,true);
  sim.bind(a); sim.bind(b); sim.bind(c); sim.bind(d); sim.start(); sc_start(13,SC_NS);
  check(a.answer==d.answer && a.extension.read()!=d.extension.read(),"equal payload control");
  return sim.result(a.checked && b.checked && c.checked && d.checked);
}
