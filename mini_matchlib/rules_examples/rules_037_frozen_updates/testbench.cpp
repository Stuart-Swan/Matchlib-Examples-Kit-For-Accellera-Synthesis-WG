#include "dut.h"
#include "../rules_common/sim.h"
#include <deque>
#include <vector>
#include <utility>

using items=std::vector<std::pair<unsigned,unsigned>>;

// Small independent holding representation. Every entry uses its own
// key. An intermediate capture changes location but keeps the credit.
struct shadow {
  std::deque<unsigned> q;
  unsigned owner=1, a=7, b=12, slot_key=0, slot=0, outstanding=0;
  bool done=false, retired=false;
  items commits;
  bool factorable=true;

  bool capture(unsigned k,bool available) {
    if (!available || slot_key || q.empty() || !k || owner!=k) return false;
    slot_key=k; slot=q.front(); q.pop_front();
    check(q.size()+1==outstanding,"capture released credit");
    return true;
  }

  void edge(bool take, bool retire, bool push, unsigned data, bool compute, bool reserved) {
    const unsigned k=owner, x=a, y=b;
    const bool can_exit=done && (retired || retire);
    if (take && !capture(k,reserved)) {
      // A direct, slotless Pop can be checked synchronously. The attempted
      // holding representation itself must fail its slot precondition.
      check(!reserved && retire && !q.empty(),"illegal factored read");
      factorable=false;
    }
    if (retire) {
      if (reserved) {
        check(slot_key==k,"consumed another owner's slot");
        commits.emplace_back(k,slot); slot_key=0;
      } else {
        check(!q.empty(),"missing old head");
        if (!q.empty()) { commits.emplace_back(k,q.front()); q.pop_front(); }
      }
      --outstanding; retired=true;
    }
    if (push) { q.push_back(data); ++outstanding; }
    if (can_exit) {
      owner=k==1 ? 2 : 0;
      a=owner ? 20 : 0; b=owner ? 30 : 0;
      retired=false; done=false;
    }
    if (compute) {
      check(k && owner==k && !done,"computation redirected to a replacement");
      a=y+1; b=x+2; done=true;
    }
    check(q.size()+unsigned(slot_key!=0)==outstanding,"bad credit balance");
  }
};

struct Top : sc_module {
  sc_in<bool> SC_NAMED(clk), SC_NAMED(rst_bar);
  msg_channel<word_t> SC_NAMED(put), SC_NAMED(get);
  sc_signal<bool> SC_NAMED(permit);
  edge_fifo<2> SC_NAMED(q);
  dut stage;
  const bool delay;
  bool checked=false;

  SC_HAS_PROCESS(Top);
  Top(sc_module_name name,bool reserve,bool stall)
    : sc_module(name),stage("stage",reserve),delay(stall) {
    q.clk(clk); q.rst_bar(rst_bar); q.put(put); q.get(get);
    stage.clk(clk); stage.rst_bar(rst_bar); stage.head(get); stage.permit(permit);
    SC_THREAD(source);
    sensitive << clk.pos();
    reset_signal_is(rst_bar,false);
    SC_THREAD(monitor);
    sensitive << clk.pos();
    reset_signal_is(rst_bar,false);
  }

  void source() {
    put.reset_push();
    wait();
    put.push(61); put.push(73);
  }

  void monitor() {
    permit=false;
    wait();
    permit=!delay;
    wait();
    shadow ref;
    items actual;
    for (int t=1; t<=6; ++t) {
      const bool take=fire(get), pop=stage.pop.read(), push=fire(put);
      const unsigned key=stage.key.read(), fresh=get.dat.read().to_uint();
      check(push==(t<=2) && take==(t==2 || t==4),"physical queue actions");
      check(pop==(t==(delay ? 3 : 2) || t==4),"process-facing Pop");
      check(stage.leave.read()==(t==3 || t==5),"premature or lost replacement");
      if (pop) actual.emplace_back(key,stage.value.read().to_uint());
      const bool compute=t>=2 && ref.owner && !ref.done;
      ref.edge(take,pop,push,put.dat.read().to_uint(),compute,stage.has_slot);
      if (t==2) permit=true;
      wait(100,SC_PS);
      check(ref.commits==actual && q.used.read()==ref.q.size(),"commit log or queue length");
      for (unsigned j=0; j<ref.q.size(); ++j)
        check(q.data[j].read()==ref.q[j],"FIFO ordinal or payload");
      check(stage.slot_key.read()==ref.slot_key && (!ref.slot_key || stage.slot.read()==ref.slot),
            "captured item lost or reassigned");
      check(stage.key.read()==ref.owner && stage.a.read()==ref.a && stage.b.read()==ref.b &&
            stage.done.read()==ref.done && stage.retired.read()==ref.retired,"wrong occurrence state");
      if (t==2 || t==4) {
        check(ref.a==(t==2 ? 13u : 31u) && ref.b==(t==2 ? 9u : 22u),"old operand pair");
        check(ref.b!=ref.a+2 && ref.b!=fresh+2,"operand alias");
      }
      if (t==3) check(ref.owner==2 && ref.a==20 && ref.b==30,"new occupant clobbered");
      if (t>=2 && t<=5)
        std::cout << name() << "  edge " << t << "  take=" << take << "  Pop=" << pop
                  << "  owner after=" << ref.owner << "  held=" << ref.slot_key
                  << "  a,b=" << ref.a << "," << ref.b << "\n";
      wait();
    }
    check(actual==items{{1,61},{2,73}} && !ref.owner && !ref.outstanding,"final state");
    check(ref.factorable==stage.has_slot,"wrong refinement applicability");
    if (!ref.factorable) std::cout << name() << "  slotless factorization rejected\n";
    checked=true;
  }

  void trace(sc_trace_file *tf) {
    const std::string p=std::string(name())+".";
    trace_bus(tf,put,p+"put"); trace_bus(tf,get,p+"get");
    sc_trace(tf,permit,p+"permit"); sc_trace(tf,stage.key,p+"key");
    sc_trace(tf,stage.a,p+"a"); sc_trace(tf,stage.b,p+"b");
    sc_trace(tf,stage.pop,p+"pop"); sc_trace(tf,stage.value,p+"value");
    sc_trace(tf,stage.done,p+"done"); sc_trace(tf,stage.leave,p+"leave");
    sc_trace(tf,stage.slot_key,p+"slot_key"); sc_trace(tf,stage.slot,p+"slot");
  }
};

int sc_main(int argc,char **argv) {
  simulation sim(argc,argv);
  Top a("coincident",true,false), b("held",true,true), c("slotless",false,false);
  sim.bind(a); sim.bind(b); sim.bind(c);
  sim.start(); sc_start(10,SC_NS);
  return sim.result(a.checked && b.checked && c.checked);
}
