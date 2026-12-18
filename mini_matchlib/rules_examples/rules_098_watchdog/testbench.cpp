#include "dut.h"
#include "../rules_common/sim.h"
#include <array>

struct sample {
  bool request, offered, accepted;
  unsigned input, output;
};

enum verdict { unresolved, matched, different, missed_bound, excluded };

// The comparison retires the target's request record on a matching
// handshake. A missing observation stops validation before that edge.
struct comparison {
  unsigned target, validated=0, outstanding=2;
  bool pending=false, aborted=false;
  verdict result=unresolved;

  explicit comparison(unsigned value) : target(value) {}

  void observe(unsigned e,const sample& s) {
    if (aborted || result!=unresolved) return;
    check(e==validated+1, "gap treated as a validated edge");
    validated=e;
    if (s.request) {
      if (s.input!=41 || outstanding!=2) { result=different; return; }
      --outstanding;
    }
    pending=s.offered && !s.accepted;
    if (s.accepted) {
      result=outstanding==1 && s.output==target ? matched : different;
      if (result==matched) --outstanding;
    }
  }

  void expire(unsigned e,unsigned promised_by) {
    if (result!=unresolved) return;
    aborted=true;
    if (promised_by && e>=promised_by && validated>=promised_by) result=missed_bound;
    std::cout << "STOP comparison target=(41," << target << ") expiry=" << e
              << " validated=" << validated << " pending=" << pending
              << " outstanding=" << outstanding << " bound=" << promised_by
              << " verdict=" << (result==missed_bound ? "missed bound" : "unresolved") << "\n";
  }
};

struct Top : sc_module {
  sc_in<bool> SC_NAMED(clk), SC_NAMED(rst_bar);
  msg_channel<word_t> SC_NAMED(req), SC_NAMED(resp);
  sc_signal<bool> SC_NAMED(stopped);
  sc_signal<unsigned> SC_NAMED(live), SC_NAMED(frozen);
  dut u{"u"};
  const unsigned accept;
  std::array<sample,10> log{};
  comparison plain{42}, bounded{42}, gap{42}, other{43};
  bool checked=false;

  SC_HAS_PROCESS(Top);
  Top(sc_module_name name,unsigned t) : sc_module(name),accept(t) {
    u.clk(clk); u.rst_bar(rst_bar); u.request(req); u.reply(resp);
#ifndef __SYNTHESIS__
    resp.disable_spawn_in();
#endif
    SC_THREAD(send); sensitive << clk.pos(); reset_signal_is(rst_bar,false);
    SC_THREAD(sink); sensitive << clk.pos(); reset_signal_is(rst_bar,false);
    SC_THREAD(monitor); sensitive << clk.pos(); reset_signal_is(rst_bar,false);
  }

  void send() { req.reset_push(); wait(); wait(); req.push(41); }
  void sink() {
    resp.rdy=false; wait(); wait(accept-1); resp.rdy=true;
    do { wait(); } while (!resp.vld.read());
    resp.rdy=false;
  }

  void monitor() {
    stopped=false; live=0; frozen=0; wait(); wait();
    unsigned n=0;
    for (unsigned e=1;e<=9;++e) {
      const sample s={fire(req),resp.vld.read(),fire(resp),
                      req.dat.read().to_uint(),resp.dat.read().to_uint()};
      log[e]=s;                             // Independent complete record
      check(s.request==(e==2) && (!s.request || s.input==41), "input");
      check(s.offered==(e>=3 && e<=accept) && (!s.offered || s.output==42), "held reply");
      check(s.accepted==(e==accept), "free-running sink");
      n+=unsigned(s.request)+unsigned(s.accepted);
      plain.observe(e,s); bounded.observe(e,s); other.observe(e,s);
      if (e!=5) gap.observe(e,s);            // Omit just edge 5 in this copy.
      if (e==5) {
        plain.expire(e,0); bounded.expire(e,5); gap.expire(e,5); other.expire(e,0);
      }
      live=n; frozen=2-plain.outstanding; stopped=plain.aborted;
      wait();
    }
    check(n==2, "incomplete independent capture");
    if (accept==4) {
      check(plain.result==matched && bounded.result==matched && gap.result==matched &&
            !plain.aborted && other.result==different, "resolved before expiry");
    } else {
      check(plain.aborted && plain.result==unresolved && plain.validated==5 &&
            plain.pending && plain.outstanding==1 && frozen.read()==1, "late evidence reused");
      check(bounded.result==missed_bound && gap.result==unresolved && gap.validated==4 &&
            other.aborted && other.result==unresolved, "unsupported timeout inference");
    }
    checked=true;
  }

  void trace(sc_trace_file *tf) {
    const std::string p=std::string(name())+".";
    trace_bus(tf,req,p+"req"); trace_bus(tf,resp,p+"resp");
    sc_trace(tf,live,p+"live"); sc_trace(tf,frozen,p+"frozen"); sc_trace(tf,stopped,p+"stopped");
  }
};

// Separate exhaustive check. The declared domain has precisely these
// two schedules. Each sends one reply and has no later transaction.
verdict search(unsigned target,const Top& early,const Top& late,unsigned through) {
  bool open=false;
  for (auto t:{&early,&late}) {
    comparison fresh(target);
    for (unsigned e=1;e<=through;++e) fresh.observe(e,t->log[e]);
    if (fresh.result==matched) return matched;
    if (fresh.result==unresolved) open=true;
  }
  return open ? unresolved : excluded;
}

int sc_main(int argc,char **argv) {
  simulation sim(argc,argv);
  Top early("early",4), late("late",7);
  sim.bind(early); sim.bind(late); sim.start(); sc_start(14,SC_NS);
  check(search(42,early,late,5)==matched && search(43,early,late,5)==unresolved,
        "domain still open at 5");
  check(search(43,early,late,7)==excluded, "two-schedule exclusion");
  comparison retry(42);
  for (unsigned e=1;e<=7;++e) retry.observe(e,late.log[e]);
  check(retry.result==matched && retry.validated==7 && late.plain.aborted,
        "fresh replay must leave old stop intact");
  std::cout << "fresh late match=7   target 43 unresolved at 5, excluded at 7\n";
  return sim.result(early.checked && late.checked);
}
