#pragma once
#include "../rules_common/attempt.h"

// Two independent processes. The writer performs P0, P1 and sends the
// acceptance token. The consumer owes exactly one Pop, D0. The same
// physical two-entry FIFO is used in every trial.
struct dut : sc_module {
  sc_in<bool> SC_NAMED(clk), SC_NAMED(rst_bar);
  sc_in<bool> SC_NAMED(site), SC_NAMED(enable);
  msg_out<word_t> SC_NAMED(data), SC_NAMED(report);
  msg_in<word_t> SC_NAMED(head);
  sc_signal<bool> SC_NAMED(retired), SC_NAMED(sent);
  sc_signal<word_t> SC_NAMED(value);
  const bool witness, omit;

  SC_HAS_PROCESS(dut);
  dut(sc_module_name name,bool serial_witness,bool fail)
    : sc_module(name),witness(serial_witness),omit(fail) {
#ifndef __SYNTHESIS__
    data.enable_port_access(); report.enable_port_access(); head.enable_port_access();
#endif
    SC_THREAD(producer);
    sensitive << clk.pos();
    reset_signal_is(rst_bar,false);
    SC_METHOD(request);
    sensitive << site << enable << rst_bar << retired;
    SC_THREAD(consumer);
    sensitive << clk.pos();
    reset_signal_is(rst_bar,false);
  }

  void producer() {
    data.vld=false; data.dat=0; report.vld=false; report.dat=0; sent=false;
    wait();
    send_word(data,10,true);
    if (witness) wait();         // Local preparation delay before issuing P1
    send_word(data,11,true);
    send_word(report,99,true);
    sent=true;
  }

  void request() { head.rdy=rst_bar && site && enable && !retired && !omit; }

  void consumer() {
    retired=false; value=0;
    wait();
    while (true) {
      if (head.vld && head.rdy) { retired=true; value=head.dat.read(); }
      wait();
    }
  }
};
