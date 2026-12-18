#pragma once
#include "../rules_common/edge_fifo.h"

// Core.SyncProtocol. The sync endpoint is already prepared. Its only
// outstanding fence prerequisite is the target Push of 0x22.
struct dut : sc_module {
  sc_in<bool> SC_NAMED(clk);
  sc_in<bool> SC_NAMED(rst_bar);
  msg_out<word_t> SC_NAMED(send);
  sync_in<> SC_NAMED(barrier);
  sc_signal<bool> SC_NAMED(target);
  sc_signal<bool> SC_NAMED(held);
  sc_signal<bool> SC_NAMED(done);
  const bool prefill;

  SC_HAS_PROCESS(dut);
  dut(sc_module_name name, bool fill) : sc_module(name), prefill(fill) {
#ifndef __SYNTHESIS__
    send.enable_port_access();
#endif
    SC_METHOD(offer);
    sensitive << target << send.vld << send.rdy << held << done;
    SC_THREAD(owner);
    sensitive << clk.pos();
    reset_signal_is(rst_bar, false);
  }

  void offer() {
    // This ungated FIFO's ready is exactly its old-space test. It is
    // independent of the peer's valid and of any current Pop.
    const bool will_push = target.read() && send.vld.read() && send.rdy.read();
    barrier.rdy = !done.read() && (held.read() || will_push);
  }

  void owner() {
    send.vld = false;
    send.dat = 0;
    target = false;
    held = false;
    done = false;
    wait();

    // Edge 1 is setup only. The optional filler has no sync of its own.
    send.vld = prefill;
    send.dat = 0x11;
    wait();
    target = true;
    send.vld = true;
    send.dat = 0x22;
    wait();
    while (true) {
      const bool hp = send.vld.read() && send.rdy.read();
      const bool hs = barrier.rdy.read() && barrier.vld.read();
      if (hp) {
        target = false;
        send.vld = false;
      }
      held = barrier.rdy.read() && !hs;
      done = done.read() || hs;
      wait();
    }
  }
};
