#pragma once
#include "../rules_common/edge_fifo.h"

enum write_case { single, consecutive, delayed };

struct dut : sc_module {
  sc_in<bool> SC_NAMED(clk), SC_NAMED(rst_bar);
  sc_in<word_t> SC_NAMED(input1);
  msg_out<word_t> SC_NAMED(report);
  sc_signal<word_t> SC_NAMED(output1), SC_NAMED(derived);
  sc_signal<word_t> SC_NAMED(captured), SC_NAMED(old_in_writer);
  const write_case kind;

  SC_HAS_PROCESS(dut);
  dut(sc_module_name name,write_case k) : sc_module(name),kind(k) {
    SC_THREAD(writer); sensitive << clk.pos(); reset_signal_is(rst_bar,false);
    SC_THREAD(reader); sensitive << clk.pos(); reset_signal_is(rst_bar,false);
  }

  void writer() {
    output1=0; old_in_writer=0; wait();
    wait();                                  // Edge 1
    const word_t v=input1.read()+10;
    if (kind==delayed) wait();                // Deliberately miss edge 2
    output1.write(v);
    old_in_writer=output1.read();             // Prior signal value in this evaluation
    wait();                                  // Succeeding Write anchor
    if (kind==consecutive) {
      output1.write(input1.read()+10);
      wait();
    }
  }

  void reader() {
    report.reset_push(); captured=0; derived=0; wait();
    wait(); wait();                          // Edge 2
    const word_t sample=output1.read();
    captured=sample;
    derived=sample+1;
    wait();                                  // Edge 3, derived is now due
    report.push(sample);
  }
};
