#include "dut.h"
#include "../rules_common/sim.h"

struct Top : sc_module {
  sc_in<bool> SC_NAMED(clk), SC_NAMED(rst_bar);
  msg_channel<word_t> SC_NAMED(link);
  sc_signal<unsigned> SC_NAMED(backlog);
  dut u{"u"};
  bool checked=false;

  SC_CTOR(Top) {
    u.clk(clk); u.rst_bar(rst_bar); u.tx(link); u.rx(link);
    SC_THREAD(monitor); sensitive << clk.pos(); reset_signal_is(rst_bar,false);
  }

  void monitor() {
    backlog=0; wait(); wait();
    unsigned writes=0, reads=0, drain=0, pins=0, peak=0, no_poll=0, both=0;
    // A negative value means empty. Track the two observable delays
    // separately without inspecting any internal library fields.
    int waiting=-1, buffered=-1;
    for (unsigned k=0;k<256;++k) {
      for (unsigned t=0;t<8;++t) {
        const unsigned bit=1u<<t;
        const bool w=(k/16 & bit)!=0, r=(k%16 & bit)!=0 || t==4 || t==5;
        const int value=(17*k+t+1)%256;
#ifdef __SYNTHESIS__
        const bool valid=w, ready=r;
        const int offered=value;
#else
        const bool valid=waiting>=0, ready=buffered<0;
        const int offered=waiting;
#endif
        check(link.vld.read()==valid && link.rdy.read()==ready, "pin offers");
        if (valid) check(link.dat.read().to_int()==offered, "pin payload or persistence");
        const bool transfer=valid && ready;
        check(fire(link)==transfer, "handshake");
        pins+=transfer;
#ifdef __SYNTHESIS__
        const bool push=transfer, pop=transfer;
        const int got=pop ? offered : 0;
#else
        if (transfer) { buffered=waiting; waiting=-1; }
        const bool push=w && waiting<0;
        const bool pop=r && buffered>=0;
        const int got=pop ? buffered : 0;
        if (pop) buffered=-1;
        if (push) waiting=value;
#endif
        wait(100,SC_PS);
        check(u.write_status.read()==(!w ? 0u : push ? 2u : 1u), "PushNB outcome");
        check(u.read_status.read()==(!r ? 0u : pop ? 2u : 1u), "PopNB outcome");
        check(u.delivered.read().to_int()==got, "PopNB payload");
        writes+=push; reads+=pop && t<4; drain+=pop && t>=4;
        no_poll+=push && !r;
        check(writes>=pins && pins>=reads+drain, "return and wire counts");
        const unsigned pending=writes-reads-drain;
        check(writes-pins==unsigned(waiting>=0) && pins-reads-drain==unsigned(buffered>=0),
              "which side still holds the word");
        if (pending>peak) peak=pending;
        both+=pending==2;
        backlog=pending;
        if (t>=5) check(pending==0, "trial did not drain");
        wait();
      }
    }
#ifdef __SYNTHESIS__
    check(writes==256 && reads==256 && !drain && !peak && !no_poll && !both, "serial totals");
#else
    check(writes==472 && reads==232 && drain==240 && peak==2 && no_poll==236 && both==136,
          "default totals");
#endif
    check(writes==pins && pins==reads+drain, "unmatched words at end");
    std::cout << "256 windows   PushNB successes=" << writes << " pins=" << pins
              << " regular Pops=" << reads << " drain Pops=" << drain
              << " PushNB successes without poll=" << no_poll << " peak=" << peak
              << " edges at two=" << both << "\n";
    checked=true;
  }

  void trace(sc_trace_file *tf) {
    trace_bus(tf,link,"link");
    sc_trace(tf,u.write_status,"write_status"); sc_trace(tf,u.read_status,"read_status");
    sc_trace(tf,u.delivered,"delivered"); sc_trace(tf,backlog,"backlog");
  }
};

int sc_main(int argc,char **argv) {
  simulation sim(argc,argv);
  Top top("top"); sim.bind(top); sim.start(); sc_start(2058,SC_NS);
  return sim.result(top.checked);
}
