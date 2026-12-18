#pragma once
#include "../rules_common/edge_fifo.h"

// A final stage with consecutive owners X=1, Y=2. Each owes one Pop
// and one simultaneous pair of local updates. Same-edge retirement can
// permit replacement, but the local computation must already be done.
struct dut : sc_module {
  sc_in<bool> SC_NAMED(clk), SC_NAMED(rst_bar), SC_NAMED(permit);
  msg_in<word_t> SC_NAMED(head);
  sc_signal<unsigned> SC_NAMED(key), SC_NAMED(slot_key);
  sc_signal<word_t> SC_NAMED(a), SC_NAMED(b), SC_NAMED(slot), SC_NAMED(value);
  sc_signal<bool> SC_NAMED(done), SC_NAMED(retired), SC_NAMED(pop), SC_NAMED(leave);
  const bool has_slot;

  SC_HAS_PROCESS(dut);
  dut(sc_module_name name,bool reserved) : sc_module(name),has_slot(reserved) {
#ifndef __SYNTHESIS__
    head.enable_port_access();
#endif
    SC_METHOD(select);
    sensitive << rst_bar << key << done << retired << permit << slot_key
              << slot << head.vld << head.dat;
    SC_THREAD(update);
    sensitive << clk.pos();
    reset_signal_is(rst_bar,false);
  }

  void select() {
    const bool req=rst_bar && key.read()!=0 && !retired;
    const bool held=slot_key.read()!=0;
    head.rdy=req && !held && (has_slot || permit);
    const bool commit=req && permit && (held || head.vld);
    pop=commit;
    value=held ? slot.read() : head.dat.read();
    leave=key.read()!=0 && done && (retired || commit);
  }

  void update() {
    key=1; a=7; b=12; done=false; retired=false; slot_key=0; slot=0;
    wait();
    wait();                 // Edge 1 loads the first FIFO item.
    while (true) {
      wait();               // Local service starts on edge 2.
      if (head.rdy && head.vld && !pop) {
        slot_key=key.read();
        slot=head.dat.read();
      }
      if (pop) { retired=true; slot_key=0; }
      if (leave) {
        if (key.read()==1) { key=2; a=20; b=30; }
        else { key=0; a=0; b=0; }
        done=false; retired=false;
      }
      if (key.read() && !done) {
        a=word_t(b.read()+1);
        b=word_t(a.read()+2);
        done=true;
      }
    }
  }
};
