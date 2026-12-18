#pragma once
#include "../rules_common/edge_fifo.h"

enum boundary { ordinary, coupled, broken };

// A stateless adapter into a depth-two FIFO. In the coupled design
// allocation takes one data word and one permit together. The permit
// has no stored payload. There is no coupling to the dequeue action.
struct adapter : sc_module {
  sc_in<bool> SC_NAMED(rst_bar);
  msg_in<word_t> SC_NAMED(data), SC_NAMED(permit);
  msg_out<word_t> SC_NAMED(put);
  const boundary kind;

  SC_HAS_PROCESS(adapter);
  adapter(sc_module_name name,boundary k) : sc_module(name),kind(k) {
#ifndef __SYNTHESIS__
    data.enable_port_access(); permit.enable_port_access(); put.enable_port_access();
#endif
    SC_METHOD(select);
    sensitive << rst_bar << data.vld << data.dat << permit.vld << put.rdy;
  }

  void select() {
    const bool space=rst_bar.read() && put.rdy.read();
    const bool bypass=kind==ordinary;
    data.rdy=space && (bypass || kind==broken || permit.vld.read());
    permit.rdy=bypass ? rst_bar.read() : space && data.vld.read();
    put.vld=data.vld.read() && (bypass || permit.vld.read());
    put.dat=data.dat.read();
  }
};
