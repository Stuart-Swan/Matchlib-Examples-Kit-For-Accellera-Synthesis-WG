#pragma once
#include "../rules_common/edge_fifo.h"

enum drive { absent, no_write, single, twice };

// Two independent unary wait sites. Record the pending Write list for
// the testbench, separately from the signal sampled by the actual reader.
struct dut : sc_module {
  sc_in<bool> SC_NAMED(clk), SC_NAMED(rst_bar);
  msg_out<word_t> SC_NAMED(result);
  sc_signal<word_t> SC_NAMED(link), SC_NAMED(sample), SC_NAMED(w0), SC_NAMED(w1);
  sc_signal<bool> SC_NAMED(writer_done), SC_NAMED(reader_done), SC_NAMED(due);
  sc_signal<unsigned> SC_NAMED(writes);
  const word_t prior, final_drive;
  const drive plan;

  SC_HAS_PROCESS(dut);
  dut(sc_module_name name,unsigned old,drive d,unsigned value)
    : sc_module(name),prior(old),final_drive(value),plan(d) {
    SC_THREAD(writer); sensitive << clk.pos(); reset_signal_is(rst_bar,false);
    SC_THREAD(reader); sensitive << clk.pos(); reset_signal_is(rst_bar,false);
  }

  void writer() {
    link=prior; due=false; writer_done=false; writes=0; w0=0; w1=0;
    wait(); wait();                     // Edge 1
    if (plan==absent) return;           // No FINISH selected.
    due=true;
    if (plan==twice) {
      link.write(0x55); w0=0x55;
      link.write(final_drive); w1=final_drive; writes=2;
    } else if (plan==single) {
      link.write(final_drive); w0=final_drive; writes=1;
    }
    wait();                             // Writer's edge-2 anchor
    due=false; writer_done=true;
  }

  void reader() {
    result.reset_push(); reader_done=false; sample=0;
    wait(); wait(); wait();             // Reader's edge-2 anchor
    const word_t x=link.read();
    sample=x; reader_done=true;
    result.push(x);
  }
};
