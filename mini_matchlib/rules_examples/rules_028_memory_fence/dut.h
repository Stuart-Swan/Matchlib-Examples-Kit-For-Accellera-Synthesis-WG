#pragma once
#include "../rules_common/split_memory.h"

// Appendix R.6. The implementation schedule is fixed separately from
// the monitor's source-path declaration. A zero cycle suppresses an op.
struct schedule {
  bool store;
  int high, peer, load;
  bool combine, copy;
};

struct dut : split_memory {
  const schedule plan;
  SC_HAS_PROCESS(dut);
  dut(sc_module_name name, schedule s) : split_memory(name), plan(s) {
    SC_THREAD(mapped_accesses);
    sensitive << clk.pos();
    reset_signal_is(rst_bar,false);
    SC_THREAD(owner);
    sensitive << clk.pos();
    reset_signal_is(rst_bar,false);
    SC_THREAD(peer);
    sensitive << clk.pos();
    reset_signal_is(rst_bar,false);
  }

  void mapped_accesses() {
    request(idle);
    wait();
    for (int t=1; t<=10; ++t) {
      if (plan.store && t==4) request(write_lo,0xb2);
      else if (t==plan.high) request(plan.combine ? merge_hi : write_hi,0xa1);
      else if (t==plan.load) request(read_lo);
      else if (plan.load && t==plan.load+1) request(read_hi);
      else if (plan.copy && t==6) request(mirror_hi);
      else request(idle);
      wait();
    }
  }

  void owner() {
    gate.reset_push();
    wait();
    wait(4);
    gate.sync_write();
  }
  void peer() {
    gate.reset_pop();
    wait();
    if (!plan.peer) return;
    wait(plan.peer-1);
    gate.sync_read();
  }
};
