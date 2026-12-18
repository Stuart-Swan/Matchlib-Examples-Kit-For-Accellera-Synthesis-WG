#pragma once
#include "../rules_common/edge_fifo.h"

// A request asks for a future configuration transaction. The old job
// still needs its multiplier on edge 5. The next job uses the new value.
enum protection { drain, retain, exposed };

struct dut : sc_module {
  sc_in<bool> SC_NAMED(clk), SC_NAMED(rst_bar);
  sc_in<word_t> SC_NAMED(cfg);
  msg_in<word_t> SC_NAMED(request);
  sync_in<> SC_NAMED(update);
  msg_out<word_t> SC_NAMED(result);
  sc_signal<word_t> SC_NAMED(saved), SC_NAMED(old_used), SC_NAMED(next_value);
  sc_signal<bool> SC_NAMED(isolated), SC_NAMED(finished), SC_NAMED(accepted);
  const protection policy;

  SC_HAS_PROCESS(dut);
  dut(sc_module_name name,protection p) : sc_module(name),policy(p) {
    SC_THREAD(controller); sensitive << clk.pos(); reset_signal_is(rst_bar,false);
    SC_THREAD(worker); sensitive << clk.pos(); reset_signal_is(rst_bar,false);
  }

  void controller() {
    request.reset_pop(); update.reset_pop(); accepted=false; next_value=0;
    wait();
    if (request.pop()!=1) return;
    accepted=true;
    if (policy==drain) while (!finished.read()) wait();
    update.sync();                        // Held ready until the actual handshake.
    next_value=cfg.read();
  }

  void worker() {
    result.reset_push(); saved=0; old_used=0; isolated=false; finished=false;
    wait(); wait();
    if (policy==retain) { saved=cfg.read(); isolated=true; }
    wait(4);
    const word_t operand=isolated.read() ? saved.read() : cfg.read();
    old_used=operand; finished=true;
    result.push(4*operand);
  }
};
