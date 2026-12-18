#include "dut.h"
#include "../rules_common/sim.h"
#include <array>

// k indexes the source decision for receipt k. The key of its input
// occurrence matters even when two inputs carry the same byte.
struct record {
  bool present=false, taken=false;
  unsigned key=0, operand=0, edge=0;
};
using records=std::array<record,3>;
using clocks=std::array<unsigned,3>;

struct Top : sc_module {
  sc_in<bool> SC_NAMED(clk), SC_NAMED(rst_bar);
  msg_channel<word_t> SC_NAMED(cmd), SC_NAMED(audit), SC_NAMED(receipt);
  dut u;
  records path{};
  clocks inputs{}, audits{}, receipts{};
  unsigned words[3]={36,37,36};
  unsigned verdict=0;
  bool checked=false;

  SC_HAS_PROCESS(Top);
  Top(sc_module_name name,bool fault) : sc_module(name),u("u",fault) {
    u.clk(clk); u.rst_bar(rst_bar); u.cmd(cmd); u.audit(audit); u.receipt(receipt);
#ifndef __SYNTHESIS__
    audit.disable_spawn_in(); receipt.disable_spawn_in();
#endif
    SC_THREAD(source); sensitive << clk.pos(); reset_signal_is(rst_bar,false);
    SC_THREAD(monitor); sensitive << clk.pos(); reset_signal_is(rst_bar,false);
  }

  void source() {
    cmd.reset_push(); wait();
    for (unsigned x:words) cmd.push(x);
  }

  // Check the earlier sites needed by the final receipt. Missing support
  // makes this candidate unusable without proving the run erroneous.
  bool supports(const records& evidence,const clocks& observed) const {
    for (unsigned k=0;k<3;++k) {
      const record& d=evidence[k];
      if (!d.present || d.key!=k || !inputs[k] || inputs[k]>d.edge ||
          d.operand!=words[k] || d.taken!=(d.operand%2==1)) return false;
      if (!receipts[k] || d.edge>=receipts[k] || (k && receipts[k-1]>=receipts[k])) return false;
      if (d.taken) {
        if (observed[k]<=d.edge || observed[k]>=receipts[k]) return false;
      } else if (observed[k]) return false;
    }
    return true;
  }

  void monitor() {
    audit.rdy=false; receipt.rdy=false;
    wait();
    receipt.rdy=true;
    unsigned ins=0, decisions=0, acks=0, count=0;
    for (unsigned e=1;e<=14;++e) {
      audit.rdy=(e>=7);
      wait();
      if (fire(cmd)) {
        check(ins<3 && cmd.dat.read()==words[ins],"input ordinal");
        if (ins<3) inputs[ins++]=e;
      }
      if (audit.vld.read()) check(audit.dat.read()==0xa1,"unexpected conditional call");
      if (fire(audit)) { audits[1]=e; ++count; }
      if (fire(receipt)) {
        check(acks<3 && receipt.dat.read()==0x40+acks,"receipt sequence");
        if (acks<3) receipts[acks++]=e;
      }
      wait(100,SC_PS);
      if (u.decisions.read()!=decisions) {
        check(decisions<3 && u.decisions.read()==decisions+1,"decision ordinal");
        if (decisions>=3) return;
        record& d=path[decisions];
        d.present=true; d.key=decisions; d.operand=u.operand.read().to_uint();
        d.taken=u.taken.read(); d.edge=e;
        check(d.operand==words[decisions] && d.taken==(decisions==1),"branch evaluator");
        ++decisions;
      }
      if (e==5 && !u.suppress) {
        check(audit.vld.read() && !count && acks==1 && path[1].taken,"missing pending audit");
      }
    }
    check(ins==3 && acks==3 && decisions==3,"complete path");
    check(count==(u.suppress ? 0u : 1u) && audits[1]==(u.suppress ? 0u : 7u),"audit membership");
    verdict=supports(path,audits);
    check(verdict==unsigned(!u.suppress),"source membership check");
    if (!u.suppress) {
      records missing=path, alias=path, forged=path;
      missing[0].present=false;
      alias[2].key=0;                     // Same value, different command.
      forged[1].taken=false;
      clocks erased=audits; erased[1]=0;
      check(!supports(missing,audits),"missing negative decision accepted");
      check(!supports(alias,audits),"borrowed input provenance accepted");
      check(!supports(forged,erased),"invented exclusion accepted");
      check(!supports(path,erased),"missing positive predecessor accepted");
    }
    std::cout << name() << " decisions=0,1,0 receipts=" << acks << " audits=" << count
              << " supported=" << verdict << "\n";
    checked=true;
  }

  void trace(sc_trace_file *tf) {
    const std::string p=std::string(name())+".";
    trace_bus(tf,cmd,p+"cmd"); trace_bus(tf,audit,p+"audit"); trace_bus(tf,receipt,p+"receipt");
    sc_trace(tf,u.decisions,p+"decisions"); sc_trace(tf,u.taken,p+"taken");
    sc_trace(tf,u.operand,p+"operand");
  }
};

int sc_main(int argc,char **argv) {
  simulation sim(argc,argv);
  Top a("valid",false), b("skipped",true);
  sim.bind(a); sim.bind(b); sim.start(); sc_start(18,SC_NS);
  return sim.result(a.checked && b.checked);
}
