#pragma once
#include "../rules_common/edge_fifo.h"

enum mapping { uncached, invalidate, update, stale };

// Core.MemLowering. One address, with value-carrying store and return
// channels on the logical side of the mapping. Only the RAM model owns X.
struct dut : sc_module {
  sc_in<bool> SC_NAMED(clk), SC_NAMED(rst_bar);
  msg_out<word_t> SC_NAMED(result);
  sync_channel<> SC_NAMED(fence);
  msg_channel<word_t> SC_NAMED(store), SC_NAMED(address), SC_NAMED(reply);
  sc_signal<word_t> SC_NAMED(ram), SC_NAMED(line);
  sc_signal<bool> SC_NAMED(valid), SC_NAMED(hit), SC_NAMED(written);
  const mapping policy;
  const word_t value;

  SC_HAS_PROCESS(dut);
  dut(sc_module_name name,mapping m,word_t x) : sc_module(name),policy(m),value(x) {
    SC_THREAD(writer); sensitive << clk.pos(); reset_signal_is(rst_bar,false);
    SC_THREAD(reader); sensitive << clk.pos(); reset_signal_is(rst_bar,false);
    SC_THREAD(memory); sensitive << clk.pos(); reset_signal_is(rst_bar,false);
  }

  void writer() {
    store.reset_push(); fence.reset_push(); wait();
    store.push(value);
    while (!written.read()) wait();       // Wait for installation before releasing reader.
    fence.sync_write();
  }

  void reader() {
    fence.reset_pop(); address.reset_push(); reply.reset_pop(); result.reset_push();
    wait();
    fence.sync_read();
    address.push(0);
    const word_t x=reply.pop();
    result.push(x & 1);                   // A lossy downstream observation.
  }

  void memory() {
    store.reset_pop(); address.reset_pop(); reply.reset_push();
    ram=5; line=5; valid=(policy!=uncached); written=false; hit=false;
    wait();
    const word_t x=store.pop();
    ram=x;
    if (policy==invalidate) valid=false;
    if (policy==update) line=x;
    // The stale control omits both coherence actions.
    written=true;
    const word_t index=address.pop();
    hit=valid.read();
    const word_t y=valid.read() ? line.read() : ram.read();
    reply.push(index==0 ? y : word_t(0));
  }
};
