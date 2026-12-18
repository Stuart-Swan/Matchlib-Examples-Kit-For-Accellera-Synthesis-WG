#pragma once
#include "../rules_common/edge_fifo.h"

// Guide section 8, "Why allow incidental movement?"
// Ingress -> A is compulsory. The following hops are optional and use
// old-empty destinations. The output valid/data registers are slot C.
struct dut : sc_module {
  sc_in<bool> SC_NAMED(clk);
  sc_in<bool> SC_NAMED(rst_bar);
  sc_in<bool> SC_NAMED(select_ab);
  msg_in<word_t> SC_NAMED(ingress);
  msg_out<word_t> SC_NAMED(terminal);
  sc_signal<bool> SC_NAMED(av);
  sc_signal<bool> SC_NAMED(bv);
  sc_signal<word_t> SC_NAMED(a);
  sc_signal<word_t> SC_NAMED(b);
  sc_signal<bool> SC_NAMED(ab);
  sc_signal<bool> SC_NAMED(bc);

  SC_CTOR(dut) {
#ifndef __SYNTHESIS__
    ingress.enable_port_access();
    terminal.enable_port_access();
#endif
    SC_METHOD(select);
    sensitive << rst_bar << av << bv << select_ab << terminal.vld;
    SC_THREAD(store);
    sensitive << clk.pos();
    reset_signal_is(rst_bar, false);
  }

  void select() {
    // No dependence on the acceptance cut or on a future demand.
    ingress.rdy = rst_bar.read() && !av.read();
    ab = select_ab.read() && av.read() && !bv.read();
    bc = bv.read() && !terminal.vld.read();
  }

  void store() {
    av = false;
    bv = false;
    a = 0;
    b = 0;
    terminal.vld = false;
    terminal.dat = 0;
    wait();
    while (true) {
      if (ingress.vld.read() && ingress.rdy.read()) {
        a = ingress.dat.read();
        av = true;
      } else if (ab.read()) av = false;

      if (ab.read()) {
        b = a.read();
        bv = true;
      } else if (bc.read()) bv = false;

      if (bc.read()) {
        terminal.dat = b.read();
        terminal.vld = true;
      } else if (terminal.vld.read() && terminal.rdy.read()) terminal.vld = false;
      wait();
    }
  }
};
