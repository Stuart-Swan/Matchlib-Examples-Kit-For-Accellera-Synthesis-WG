#include "dut.h"
#include "../rules_common/sim.h"
#include <map>
#include <vector>

struct Record {
  bool response;
  unsigned word;
};

struct Ledger {
  std::map<unsigned,unsigned> questions, answers;
  bool unique = true;

  void insert(const Record& r) {
    auto& table = r.response ? answers : questions;
    if (!table.emplace(r.word>>4,r.word&15).second) unique = false;
  }

  bool valid() const {
    if (!unique) return false;
    for (const auto& reply : answers) {
      const auto it = questions.find(reply.first);
      if (it==questions.end() || reply.second!=it->second+1) return false;
    }
    return true;
  }

  bool operator==(const Ledger& other) const {
    return unique==other.unique && questions==other.questions && answers==other.answers;
  }
};

struct Top : sc_module {
  sc_in<bool> SC_NAMED(clk), SC_NAMED(rst_bar);
  msg_channel<word_t> SC_NAMED(q), SC_NAMED(r);
  sc_signal<bool> SC_NAMED(valid), SC_NAMED(naive);
  sc_signal<unsigned> SC_NAMED(first_fault);
  dut u;
  const unsigned expected;
  Ledger forward, backward;
  bool checked = false, earlier = false;
  unsigned bad = 0;

  SC_HAS_PROCESS(Top);
  Top(sc_module_name name,unsigned start,unsigned finish,unsigned answer,unsigned fault)
    : sc_module(name),u("u",start,finish,answer),expected(fault) {
    u.clk(clk); u.rst_bar(rst_bar); u.request(q); u.response(r);
#ifndef __SYNTHESIS__
    q.disable_spawn_in(); r.disable_spawn_in();
#endif
    SC_THREAD(monitor); sensitive << clk.pos(); reset_signal_is(rst_bar,false);
  }

  void monitor() {
    q.rdy = false; r.rdy = false;
    valid = true; naive = true; first_fault = 0;
    wait();
    q.rdy = true; r.rdy = true;
    wait();
    unsigned q_time = 0, r_time = 0;
    for (unsigned e=1; e<=7; ++e) {
      std::vector<Record> bucket;
      if (fire(q)) {
        q_time = e;
        bucket.push_back({false,q.dat.read().to_uint()});
      }
      if (fire(r)) {
        r_time = e;
        bucket.push_back({true,r.dat.read().to_uint()});
      }
      check(fire(q)==(e==u.req_edge) && fire(r)==(e==u.rsp_edge), "endpoint timing");
      if (fire(q)) check(q.dat.read()==0x17, "request key or data");
      if (fire(r)) check(r.dat.read()==u.reply, "response key or data");

      for (const auto& item : bucket) forward.insert(item);
      bool interim = true;
      for (auto it=bucket.rbegin(); it!=bucket.rend(); ++it) {
        backward.insert(*it);
        if (!backward.valid()) interim=false;   // Deliberately premature check
      }
      check(forward==backward && forward.valid()==backward.valid(), "logger order leaked");
      const bool ok = forward.valid();
      valid = ok; naive = interim;              // naive only tests nonempty buckets
      if (!ok && !bad) bad=e;
      first_fault = bad;
      check(ok==(!r_time || (q_time && u.reply==0x18)), "merged ledger verdict");
      if (bucket.size()==2 && ok) check(!interim, "lost premature-check counterexample");
      wait();
    }
    check(bad==expected && q_time && r_time, "first failing checkpoint");
    earlier = q_time<r_time;
    std::cout << name() << "   Q=" << q_time << " R=" << r_time
              << " final valid=" << forward.valid() << " first failure=" << bad
              << " strictly earlier=" << earlier << "\n";
    checked = true;
  }

  void trace(sc_trace_file *tf) {
    const std::string p=std::string(name())+".";
    trace_bus(tf,q,p+"q"); trace_bus(tf,r,p+"r");
    sc_trace(tf,valid,p+"valid"); sc_trace(tf,naive,p+"naive");
    sc_trace(tf,first_fault,p+"fault");
  }
};

int sc_main(int argc,char **argv) {
  simulation sim(argc,argv);
  Top a("together",3,3,0x18,0), b("spaced",2,5,0x18,0), c("reverse",4,2,0x18,2);
  Top d("wrong_byte",3,3,0x19,3), f("wrong_key",3,3,0x28,3);
  sim.bind(a); sim.bind(b); sim.bind(c); sim.bind(d); sim.bind(f);
  sim.start(); sc_start(13,SC_NS);
  check(a.forward==b.forward && b.forward==c.forward, "timing changed the final ledger");
  check(!a.earlier && b.earlier && !c.earlier, "strict timing was not distinguished");
  check(c.forward.valid() && c.bad==2, "later success erased a bad prefix");
  return sim.result(a.checked && b.checked && c.checked && d.checked && f.checked);
}
