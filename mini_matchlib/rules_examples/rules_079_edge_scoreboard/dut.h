#pragma once
#include "../rules_common/edge_fifo.h"

// Independent generators of request and response records for the monitor.
// Upper nibble = transaction key, lower nibble = value. Each generator
// emits exactly one occurrence. Neither consumes the other one's pins.
struct dut : sc_module {
  sc_in<bool> SC_NAMED(clk), SC_NAMED(rst_bar);
  msg_out<word_t> SC_NAMED(request), SC_NAMED(response);
  const unsigned req_edge, rsp_edge, reply;

  SC_HAS_PROCESS(dut);
  dut(sc_module_name name,unsigned q,unsigned r,unsigned x)
    : sc_module(name),req_edge(q),rsp_edge(r),reply(x) {
    SC_THREAD(ask); sensitive << clk.pos(); reset_signal_is(rst_bar,false);
    SC_THREAD(answer); sensitive << clk.pos(); reset_signal_is(rst_bar,false);
  }

  void ask() {
    request.reset_push(); wait();
    wait(req_edge-1);
    request.push(0x17);
  }

  void answer() {
    response.reset_push(); wait();
    wait(rsp_edge-1);
    response.push(reply);
  }
};
