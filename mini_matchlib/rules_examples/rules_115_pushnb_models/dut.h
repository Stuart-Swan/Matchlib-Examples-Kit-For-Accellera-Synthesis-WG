#pragma once
// Reuse exactly the unmodified library caller and 256 windows of 100.
#include "../rules_100_nb_windows/dut.h"

// Two locations with an explicit wire between them. Each slot first
// transfers an OLD pending offer into an empty input skid if possible.
// The API can then consume that word or refill the pending offer.
struct split_model : sc_module {
  sc_in<bool> SC_NAMED(clk), SC_NAMED(rst_bar);
  msg_in<word_t> SC_NAMED(put);
  msg_out<word_t> SC_NAMED(get);
  msg_channel<word_t> SC_NAMED(wire);
  sc_signal<bool> SC_NAMED(pending), SC_NAMED(skid);
  sc_signal<word_t> SC_NAMED(offer), SC_NAMED(buffer);

  SC_CTOR(split_model) {
#ifndef __SYNTHESIS__
    put.enable_port_access(); get.enable_port_access();
    wire.disable_spawn_in(); wire.disable_spawn_out();
#endif
    SC_METHOD(route); sensitive << pending << skid << offer << buffer << rst_bar;
    SC_THREAD(store); sensitive << clk.pos(); reset_signal_is(rst_bar,false);
  }

  void route() {
    const bool p=pending.read(), s=skid.read();
    wire.vld=p; wire.dat=offer.read(); wire.rdy=rst_bar.read() && !s;
    put.rdy=rst_bar.read() && (!p || !s);
    get.vld=s || p;
    get.dat=s ? buffer.read() : offer.read();
  }

  void store() {
    pending=false; skid=false; offer=0; buffer=0;
    wait();
    while (true) {
      const bool move=wire.vld.read() && wire.rdy.read();
      const bool write=put.vld.read() && put.rdy.read();
      const bool read=get.vld.read() && get.rdy.read();
      pending=(pending.read() && !move) || write;
      skid=(skid.read() || move) && !read;
      if (move) buffer=offer.read();
      if (write) offer=put.dat.read();
      wait();
    }
  }
};
