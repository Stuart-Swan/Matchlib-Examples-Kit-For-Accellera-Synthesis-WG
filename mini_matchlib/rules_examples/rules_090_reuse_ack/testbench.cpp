#include "dut.h"
#include "../rules_common/sim.h"

struct Top : sc_module {
  sc_in<bool> SC_NAMED(clk), SC_NAMED(rst_bar);
  msg_channel<word_t> SC_NAMED(req), SC_NAMED(job), SC_NAMED(ack), SC_NAMED(reply);
  msg_channel<word_t> SC_NAMED(reuse);
  edge_fifo<> forward{"forward"}, reverse{"reverse"};
  issuer src;
  worker dst;
  bool checked=false;
  unsigned id=0;

  SC_HAS_PROCESS(Top);
  Top(sc_module_name name,release_policy how,bool slow)
      : sc_module(name),src("src",how),dst("dst",slow) {
    src.clk(clk); src.rst_bar(rst_bar); src.request(req); src.reply(reply); src.reuse(reuse);
    dst.clk(clk); dst.rst_bar(rst_bar); dst.job(job); dst.ack(ack);
    forward.clk(clk); forward.rst_bar(rst_bar); forward.put(req); forward.get(job);
    reverse.clk(clk); reverse.rst_bar(rst_bar); reverse.put(ack); reverse.get(reply);
    SC_THREAD(new_owner); sensitive << clk.pos(); reset_signal_is(rst_bar,false);
    SC_THREAD(monitor); sensitive << clk.pos(); reset_signal_is(rst_bar,false);
  }

  void new_owner() { reuse.reset_pop(); wait(); id=reuse.pop().to_uint(); }

  void monitor() {
#ifdef __SYNTHESIS__
    const unsigned sent=2, taken=dst.slow ? 7 : 3, call=taken;
#else
    const unsigned sent=1, taken=3, call=dst.slow ? 6 : 3;
#endif
    const unsigned done=call+2, earliest=done+2;
    const unsigned release=src.policy==acknowledged ? earliest+1 :
                           sent+1+(src.policy==timed ? 4 : 0);
    // A serial caller can start the reply Pop only after its preceding
    // reuse Push returns. The timer can therefore delay the drain.
#ifdef __SYNTHESIS__
    const unsigned response=src.policy!=acknowledged && release>=earliest ? release+1 : earliest;
#else
    const unsigned response=earliest;
#endif
    unsigned hazard=0;
    wait(); wait();
    for (unsigned e=1;e<=15;++e) {
      check(fire(req)==(e==2) && fire(job)==(e==taken), "forward transfers");
      check(fire(ack)==(e==done+1) && fire(reply)==(e==response), "reverse transfers");
      check(fire(reuse)==(e==release), "reuse edge");
      for (auto c:{&req,&job,&ack,&reply,&reuse})
        if (fire(*c)) check(c->dat.read()==0x31, "resource tag");
      // The old owner must have finished on a strictly earlier edge.
      if (fire(reuse) && !dst.finished.read()) hazard=e;
      if (src.policy==acknowledged && fire(reuse))
        check(src.confirmed.read(), "missing matching reply");
      wait(100,SC_PS);
      check(src.sent.read()==(e>=sent) && src.confirmed.read()==(e>=response),
            "issuer API return");
      check(dst.accepted.read()==(e>=call) && dst.finished.read()==(e>=done),
            "worker lifetime");
      check(forward.used.read()==unsigned(e>=2 && e<taken) &&
            reverse.used.read()==unsigned(e>done && e<response), "FIFO inventory");
      wait();
    }
    const bool unsafe=src.policy==on_return || (src.policy==timed && dst.slow);
    check(hazard==(unsafe ? release : 0u) && id==0x31, "reuse verdict or identity");
    std::cout << name() << "   Push return=" << sent << " head=" << taken
              << " Pop return=" << call << " done=" << done << " reply=" << response
              << " reuse=" << release << " hazard=" << hazard << "\n";
    checked=true;
  }

  void trace(sc_trace_file *tf) {
    const std::string p=std::string(name())+".";
    trace_bus(tf,req,p+"req"); trace_bus(tf,job,p+"job");
    trace_bus(tf,ack,p+"ack"); trace_bus(tf,reply,p+"reply"); trace_bus(tf,reuse,p+"reuse");
    sc_trace(tf,src.sent,p+"sent"); sc_trace(tf,src.confirmed,p+"confirmed");
    sc_trace(tf,dst.accepted,p+"accepted"); sc_trace(tf,dst.finished,p+"finished");
    sc_trace(tf,forward.used,p+"forward"); sc_trace(tf,reverse.used,p+"reverse");
  }
};

int sc_main(int argc,char **argv) {
  simulation sim(argc,argv);
  Top a("now_fast",on_return,false), b("now_slow",on_return,true);
  Top c("timer_fast",timed,false), d("timer_slow",timed,true);
  Top e("ack_fast",acknowledged,false), f("ack_slow",acknowledged,true);
  Top* trials[]={&a,&b,&c,&d,&e,&f};
  for (auto t:trials) sim.bind(*t);
  sim.start(); sc_start(19,SC_NS);
  bool ok=true;
  for (auto t:trials) ok &= t->checked;
  return sim.result(ok);
}
