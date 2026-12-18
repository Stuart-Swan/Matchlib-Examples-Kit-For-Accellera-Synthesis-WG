#pragma once
#include "../rules_common/edge_fifo.h"

enum sequence_kind { send_first, receive_first, overlap, native_calls };

// One outgoing and one incoming endpoint. Both data values are
// independent constants. The pin versions declare no endpoint storage.
struct endpoint : sc_module {
  sc_in<bool> SC_NAMED(clk), SC_NAMED(rst_bar);
  msg_out<word_t> SC_NAMED(tx);
  msg_in<word_t> SC_NAMED(rx);
  sc_signal<bool> SC_NAMED(done);
  sc_signal<word_t> SC_NAMED(value);
  const sequence_kind seq;
  const unsigned byte;

  SC_HAS_PROCESS(endpoint);
  endpoint(sc_module_name name,sequence_kind s,unsigned b)
      : sc_module(name),seq(s),byte(b) {
    if (seq==native_calls) {
      SC_THREAD(calls); sensitive << clk.pos(); reset_signal_is(rst_bar,false);
    } else {
#ifndef __SYNTHESIS__
      tx.enable_port_access(); rx.enable_port_access();
#endif
      SC_THREAD(pins); sensitive << clk.pos(); reset_signal_is(rst_bar,false);
    }
  }
  void calls() {
    tx.reset_push(); rx.reset_pop(); value=0; done=false; wait();
    tx.push(byte);
    value=rx.pop();
    done=true;
  }
  void pins() {
    tx.vld=false; tx.dat=0; rx.rdy=false; value=0; done=false;
    wait();
    bool sent=false, taken=false;
    while (!sent || !taken) {
      tx.dat=byte;
      tx.vld=!sent && (seq!=receive_first || taken);
      rx.rdy=!taken && (seq!=send_first || sent);
      wait();
      if (tx.vld.read() && tx.rdy.read()) sent=true;
      if (rx.vld.read() && rx.rdy.read()) { value=rx.dat.read(); taken=true; }
    }
    tx.vld=false; rx.rdy=false; done=true;
  }
};
