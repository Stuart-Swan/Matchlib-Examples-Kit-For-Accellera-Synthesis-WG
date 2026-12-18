#pragma once
#include "../rules_common/edge_fifo.h"

// The low two bits of the first command are IRQ_a and IRQ_b. Return
// the grant, then accept one command chosen by the live testbench.
struct dut : sc_module {
  sc_in<bool> SC_NAMED(clk), SC_NAMED(rst_bar);
  msg_in<word_t> SC_NAMED(commands);
  msg_out<word_t> SC_NAMED(grants);
  sc_signal<word_t> SC_NAMED(request), SC_NAMED(followup);
  sc_signal<bool> SC_NAMED(done);
  const unsigned delay;

  SC_HAS_PROCESS(dut);
  dut(sc_module_name name,unsigned latency) : sc_module(name),delay(latency) {
    SC_THREAD(run); sensitive << clk.pos(); reset_signal_is(rst_bar,false);
  }

  void run() {
    commands.reset_pop(); grants.reset_push();
    request = 0; followup = 0; done = false;
    wait();
    const word_t cmd = commands.pop();
    request = cmd;
    wait(delay);
    grants.push(cmd[0] ? 1 : cmd[1] ? 2 : 0);
    followup = commands.pop();
    done = true;
  }
};
