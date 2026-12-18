#pragma once
#include "../rules_common/edge_fifo.h"

// Each command causes a receipt. An odd command also requires an audit
// before that receipt. Keep the branch result even when there is no audit.
struct dut : sc_module {
  sc_in<bool> SC_NAMED(clk), SC_NAMED(rst_bar);
  msg_in<word_t> SC_NAMED(cmd);
  msg_out<word_t> SC_NAMED(audit), SC_NAMED(receipt);
  sc_signal<unsigned> SC_NAMED(decisions);
  sc_signal<bool> SC_NAMED(taken);
  sc_signal<word_t> SC_NAMED(operand);
  const bool suppress;

  SC_HAS_PROCESS(dut);
  dut(sc_module_name name,bool drop) : sc_module(name),suppress(drop) {
#ifndef __SYNTHESIS__
    audit.enable_port_access();
#endif
    SC_THREAD(run); sensitive << clk.pos(); reset_signal_is(rst_bar,false);
  }

  void run() {
    cmd.reset_pop(); receipt.reset_push(); audit.vld=false; audit.dat=0;
    decisions=0; taken=false; operand=0;
    wait();
    for (unsigned k=0;k<3;++k) {
      const word_t x=cmd.pop();
      const bool required=x[0];
      operand=x; decisions=k+1; taken=required;
      if (required && !suppress) {
        audit.dat=0xa0+k; audit.vld=true;
        do { wait(); } while (!audit.rdy.read());
        audit.vld=false;
      }
      receipt.push(0x40+k);
    }
  }
};
