#pragma once
#include "../rules_common/edge_fifo.h"

// R2/E2, pending Writes and reset. The two private assignments have a
// single successor site. The scoped restart is distinct from power-up.
struct dut : sc_module {
  sc_in<bool> SC_NAMED(clk), SC_NAMED(rst_bar), SC_NAMED(restart);
  sync_out<> SC_NAMED(anchor);
  sc_signal<bool> SC_NAMED(live), SC_NAMED(start);
  sc_signal<word_t> SC_NAMED(pending), SC_NAMED(held), SC_NAMED(link);
  const bool eligible;

  SC_HAS_PROCESS(dut);
  dut(sc_module_name name,bool transfer_first) : sc_module(name), eligible(transfer_first) {
    SC_METHOD(offer);
    sensitive << live << restart << anchor.rdy << pending << held;
    SC_THREAD(owner);
    sensitive << clk.pos();
    reset_signal_is(rst_bar,false);
  }

  void offer() {
    const bool present=live && (!restart || eligible);
    anchor.vld=present;
    link=(present && anchor.rdy) ? pending.read() : held.read();
  }

  void owner() {
    pending=0; held=9; live=false; start=false;
    wait();
    wait();                    // Initial anchor on edge 1
    pending.write(17);
    pending.write(29);
    live=true;
    while (true) {
      wait();
      if (anchor.vld && anchor.rdy) {
        held=pending.read();
        live=false;
      }
      if (restart) {
        // The ending sample has already been established. Initialization
        // can now replace the register without changing that sample.
        held=0; pending=0; live=false;
        wait();
        start=true;            // First new user step. No Write at START.
        wait();
        start=false;
        return;
      }
    }
  }
};
