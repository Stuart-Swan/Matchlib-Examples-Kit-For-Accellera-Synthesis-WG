#pragma once
#include "../rules_common/attempt.h"

// Lemma B3. Both owners reach their target operation on edge 2.
// An optional older word occupies the FIFO before this test begins.
struct dut : sc_module {
  sc_in<bool> SC_NAMED(clk), SC_NAMED(rst_bar);
  msg_out<word_t> SC_NAMED(out);
  msg_in<word_t> SC_NAMED(in1);
  sc_signal<bool> SC_NAMED(p_done), SC_NAMED(d_done), SC_NAMED(p_ok), SC_NAMED(d_ok);
  sc_signal<word_t> SC_NAMED(result);
  const bool fill, nb;

  SC_HAS_PROCESS(dut);
  dut(sc_module_name name,bool preload,bool poll) : sc_module(name),fill(preload),nb(poll) {
#ifndef __SYNTHESIS__
    out.enable_port_access(); in1.enable_port_access();
#endif
    SC_THREAD(sender);
    sensitive << clk.pos();
    reset_signal_is(rst_bar,false);
    SC_THREAD(receiver);
    sensitive << clk.pos();
    reset_signal_is(rst_bar,false);
  }

  void sender() {
    out.vld=false; out.dat=0; p_done=false; p_ok=false;
    wait();
    if (fill) send_word(out,17,true);
    else wait();
    p_ok=send_word(out,42, !nb);
    p_done=true;
  }

  void receiver() {
    in1.rdy=false; d_done=false; d_ok=false; result=0;
    wait();
    wait();
    word_t word=0;
    bool ok=true;
#ifdef __SYNTHESIS__
    if (nb) ok=in1.pop_nb(word);
    else word=in1.pop();
#else
    in1.rdy=true;
    do { wait(); } while (!nb && !in1.vld);
    ok=in1.vld.read();
    if (ok) word=in1.dat.read();
    in1.rdy=false;
#endif
    if (ok) result=word;
    d_ok=ok; d_done=true;
  }
};
