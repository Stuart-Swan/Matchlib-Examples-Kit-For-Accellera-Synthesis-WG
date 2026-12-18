#pragma once
#include "../rules_common/attempt.h"

// R.6, successful poll before a wait. Only the last variant overlaps
// a prepared unary release with the blocking request.
enum trial_kind { poll, miss, blocking, prepared };

struct dut : sc_module {
  sc_in<bool> SC_NAMED(clk), SC_NAMED(rst_bar);
  msg_out<word_t> SC_NAMED(out);
  sc_signal<bool> SC_NAMED(decided), SC_NAMED(success), SC_NAMED(released);
  const trial_kind mode;

  SC_HAS_PROCESS(dut);
  dut(sc_module_name name, trial_kind k) : sc_module(name), mode(k) {
#ifndef __SYNTHESIS__
    out.enable_port_access();
#endif
    SC_THREAD(owner);
    sensitive << clk.pos();
    reset_signal_is(rst_bar, false);
  }

  void owner() {
    out.vld = false; out.dat = 0;
    decided = false; success = false; released = false;
    wait();
    if (mode == miss) send_word(out, 0x11, true);
    else wait();

    if (mode == prepared) {
      // Explicit scheduled controller. The next eligible clock is the
      // target, with the Push commit as the final release prerequisite.
      out.dat = 0x42; out.vld = true;
      do { wait(); } while (!out.rdy.read());
      out.vld = false;
      success = true;
      decided = true;
      released = true;
    } else {
      success = send_word(out, 0x42, mode == blocking);
      decided = true;
      wait();                  // S is the immediate unary successor.
      released = true;
    }
  }
};
