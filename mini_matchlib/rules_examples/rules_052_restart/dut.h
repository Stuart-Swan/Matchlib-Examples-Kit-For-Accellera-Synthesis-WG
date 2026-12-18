#pragma once
#include "../rules_common/edge_fifo.h"

// The local protocol has two initialization edges. Only the second
// reaches user code. An asserted edge always clears initialization.
struct dut : sc_module {
  sc_in<bool> SC_NAMED(clk), SC_NAMED(rst_bar), SC_NAMED(local_reset);
  msg_out<word_t> SC_NAMED(report);
  sc_signal<bool> SC_NAMED(occurrence), SC_NAMED(start);
  sc_signal<unsigned> SC_NAMED(phase);
  enum state { running, held, initializing };
  const bool every_edge;

  SC_HAS_PROCESS(dut);
  dut(sc_module_name name,bool repeat) : sc_module(name),every_edge(repeat) {
    SC_THREAD(control); sensitive << clk.pos(); reset_signal_is(rst_bar,false);
    SC_THREAD(send); sensitive << clk.pos(); reset_signal_is(rst_bar,false);
  }

  void control() {
    phase = running; occurrence = false; start = false;
    wait(); wait();
    while (true) {
      occurrence = false; start = false;
      if (local_reset) {
        occurrence = every_edge || phase.read()!=held;
        phase = held;
      } else if (phase.read()==held) {
        phase = initializing;
      } else if (phase.read()==initializing) {
        phase = running;
        start = true;
      }
      wait();
    }
  }

  // An external reporter reacts to actual START pulses only.
  void send() {
    report.reset_push();
    wait();
    while (true) {
      if (start.read()) report.push(0x64);
      wait();
    }
  }
};
