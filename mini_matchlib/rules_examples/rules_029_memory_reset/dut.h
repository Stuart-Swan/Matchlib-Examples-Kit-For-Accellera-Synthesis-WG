#pragma once
#include "../rules_common/split_memory.h"

// SP4 selects eligibility before the edge. SP6 has a real unary clock
// target, with no dummy peer. The local reset leaves the RAM powered.
enum priority_rule { reset_only, finish_both, drop_byte };

struct dut : split_memory {
  sc_in<bool> SC_NAMED(owner_reset), SC_NAMED(other_reset);
  sc_signal<bool> SC_NAMED(unary_done), SC_NAMED(next_epoch);
  sc_signal<unsigned> SC_NAMED(phase), SC_NAMED(other_count);
  const bool unary;
  const priority_rule policy;
  enum stage { quiet, low, pending, target, finished };

  SC_HAS_PROCESS(dut);
  dut(sc_module_name name,bool solo,priority_rule rule)
    : split_memory(name), unary(solo), policy(rule) {
    SC_METHOD(drive);
    sensitive << phase << next_epoch << owner_reset << rst_bar;
    SC_THREAD(owner);
    sensitive << clk.pos();
    reset_signal_is(rst_bar,false);
    SC_THREAD(unrelated);
    sensitive << clk.pos();
    reset_signal_is(rst_bar,false);
  }

  void drive() {
    const bool eligible=!(owner_reset && policy==reset_only);
    const bool due=phase.read()==target;
    const bool offered=phase.read()==pending || due;
    gate.vld=!unary && offered && eligible;
    gate.rdy=!unary && due;        // The receiver is in a separate domain.
    if (phase.read()==low) request(write_lo, next_epoch ? 0xd4 : 0xb2);
    else if (due && eligible && !(owner_reset && policy==drop_byte))
      request(write_hi, next_epoch ? 0xc3 : 0xa1);
    else request(idle);
  }

  void owner() {
    phase=quiet; next_epoch=false; unary_done=false;
    wait();
    wait(2);
    phase=low;
    wait();
    phase=pending;                 // The old key is live on edge 4.
    wait();
    while (true) {
      phase=target;
      wait();                      // First eligible unary target, or paired sample
      const bool reset=owner_reset.read();
      unary_done=unary && !(reset && policy==reset_only);
      phase=finished;
      if (!reset) {
        wait();
        unary_done=false;
        return;
      }
      // Boundary disposition is final. The same site runs once more.
      next_epoch=true;
      wait();
      unary_done=false;
      phase=low;
      wait();
    }
  }

  void unrelated() {
    other_count=0;
    wait();
    while (true) {
      other_count=other_reset ? 0 : other_count.read()+1;
      wait();
    }
  }
};
