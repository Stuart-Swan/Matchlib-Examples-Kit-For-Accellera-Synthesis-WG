#pragma once
#include "../rules_common/edge_fifo.h"

// Q.CT.InputStagingResidue. The positive FIFO upstream uses old space.
// Inside the two stages a departing resident may be replaced on its edge.
struct dut : sc_module {
  sc_in<bool> SC_NAMED(clk);
  sc_in<bool> SC_NAMED(rst_bar);
  msg_in<word_t> SC_NAMED(capture);
  msg_out<word_t> SC_NAMED(retire);  // vld/dat are the b registers
  sc_signal<bool> SC_NAMED(a_valid);
  sc_signal<word_t> SC_NAMED(a);
  sc_signal<bool> SC_NAMED(move);

  SC_CTOR(dut) {
#ifndef __SYNTHESIS__
    capture.enable_port_access();
    retire.enable_port_access();
#endif
    SC_METHOD(select_moves);
    sensitive << a_valid << retire.vld << retire.rdy;
    SC_THREAD(shift);
    sensitive << clk.pos();
    reset_signal_is(rst_bar, false);
  }

  void select_moves() {
    const bool leave = retire.vld.read() && retire.rdy.read();
    const bool advance = a_valid.read() && (!retire.vld.read() || leave);
    move = advance;
    capture.rdy = !a_valid.read() || advance;
  }

  void shift() {
    a_valid = false;
    a = 0;
    retire.vld = false;
    retire.dat = 0;
    wait();
    while (true) {
      // sc_signal updates are deferred. Each operation reads its OLD source.
      if (move.read()) {
        retire.dat = a.read();
        retire.vld = true;
      } else if (retire.vld.read() && retire.rdy.read()) {
        retire.vld = false;
      }

      if (capture.vld.read() && capture.rdy.read()) {
        a = capture.dat.read();
        a_valid = true;
      } else if (move.read()) {
        a_valid = false;
      }
      wait();
    }
  }
};
