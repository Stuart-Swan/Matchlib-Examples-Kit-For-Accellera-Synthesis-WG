#pragma once
#include "../rules_common/edge_fifo.h"

// One producer occurrence and one consuming Pop per epoch at most.
// Thus (epoch, fixed endpoint) identifies the occurrence in this test.
enum strategy { baseline, guarded, bits_only };

struct dut : sc_module {
  sc_in<bool> SC_NAMED(clk), SC_NAMED(rst_bar), SC_NAMED(peek), SC_NAMED(take);
  sc_in<unsigned> SC_NAMED(epoch);
  msg_in<word_t> SC_NAMED(head);
  msg_out<word_t> SC_NAMED(out);
  sc_signal<word_t> SC_NAMED(key), SC_NAMED(candidate), SC_NAMED(operand);
  sc_signal<unsigned> SC_NAMED(tag), SC_NAMED(writer), SC_NAMED(used_tag);
  sc_signal<bool> SC_NAMED(valid), SC_NAMED(returned), SC_NAMED(evaluated), SC_NAMED(reused);
  const strategy mode;

  SC_HAS_PROCESS(dut);
  dut(sc_module_name name,strategy m) : sc_module(name),mode(m) {
#ifndef __SYNTHESIS__
    head.enable_port_access(); out.enable_port_access();
#endif
    SC_THREAD(run); sensitive << clk.pos(); reset_signal_is(rst_bar,false);
  }

  void run() {
    // key, candidate and tag intentionally retain their physical bits.
    valid = false; returned = false; evaluated = false; reused = false;
    operand = 0; writer = 0; used_tag = 0;
    head.rdy = false; out.vld = false; out.dat = 0;
    wait();
    while (!take.read()) {
      if (mode!=baseline && peek.read() && head.vld.read()) {
        key = head.dat.read(); tag = epoch.read();
        candidate = 2*head.dat.read()+1;
        valid = true;
      }
      wait();
    }
    head.rdy = true;                          // Actual Pop starts here.
    do { wait(); } while (!head.vld.read());
    head.rdy = false;
    operand = head.dat.read(); writer = epoch.read(); returned = true;
    wait();                                   // Legal evaluation after Pop
    const bool same = key.read()==operand.read();
    const bool hit = same && (mode==bits_only ||
                     (valid.read() && tag.read()==writer.read()));
    evaluated = true; reused = hit;
    used_tag = hit ? tag.read() : writer.read();
    const word_t y = hit ? candidate.read() : word_t(2*operand.read()+1);
    out.dat = y; out.vld = true;
    do { wait(); } while (!out.rdy.read());
    out.vld = false;
    while (true) wait();
  }
};
