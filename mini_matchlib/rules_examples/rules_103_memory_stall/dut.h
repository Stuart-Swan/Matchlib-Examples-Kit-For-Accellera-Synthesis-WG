#pragma once
#include "../rules_common/edge_fifo.h"

// MP5. Each instance runs its own client, memory and unrelated producer.
// The concrete path takes a hidden staging step before waiting for service.
struct dut : sc_module {
  sc_in<bool> SC_NAMED(clk), SC_NAMED(rst_bar);
  msg_channel<word_t> SC_NAMED(request), SC_NAMED(reply);
  msg_out<word_t> SC_NAMED(side), SC_NAMED(result);
  sc_signal<bool> SC_NAMED(staged), SC_NAMED(busy);
  sc_signal<word_t> SC_NAMED(slot);
  const bool split, service, corrupt;

  SC_HAS_PROCESS(dut);
  dut(sc_module_name name,bool physical,bool grant,bool fault=false)
    : sc_module(name),split(physical),service(grant),corrupt(fault) {
#ifndef __SYNTHESIS__
    side.enable_port_access();
#endif
    SC_THREAD(client); sensitive << clk.pos(); reset_signal_is(rst_bar,false);
    SC_THREAD(memory); sensitive << clk.pos(); reset_signal_is(rst_bar,false);
    SC_THREAD(independent); sensitive << clk.pos(); reset_signal_is(rst_bar,false);
  }

  void client() {
    request.reset_push(); reply.reset_pop(); result.reset_push();
    wait();
    request.push(3);
    const word_t x=reply.pop();           // This call can stay open.
    result.push(x+1);
  }

  void memory() {
    request.reset_pop(); reply.reset_push(); staged=false; busy=false; slot=0;
    wait();
    const word_t address=request.pop();
    busy=true;
    const word_t data=0x40+address;
    if (split) {
      wait(2); slot=data; staged=true;
      wait(3);
    } else {
      wait(5);
    }
    if (!service) { while (true) wait(); }
    reply.push(split ? slot.read() : data);
    // Keep the accounting signals tied to the physical handshake.
    while (busy.read()) {
      if (reply.vld.read() && reply.rdy.read()) {
        busy=false; staged=false;
        return;
      }
      wait();
    }
  }

  void independent() {
    side.vld=false; side.dat=0;
    wait();
    for (unsigned i=1;;++i) {
      wait();
      side.dat=(corrupt && i==2) ? 0xee : i;
      side.vld=true;
      do { wait(); } while (!side.rdy.read());
      side.vld=false;
    }
  }
};
