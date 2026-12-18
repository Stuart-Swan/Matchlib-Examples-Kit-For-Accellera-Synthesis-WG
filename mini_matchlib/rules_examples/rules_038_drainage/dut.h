#pragma once
#include "../rules_common/edge_fifo.h"

// Appendix R.6. Stage IDs hold X=1 (older), Y=2 (younger), or 0.
// Moves can enter only locations empty at the beginning of the edge.
enum behavior { wait_for_x, compress, new_reach, freeze_x, freeze_y, upstream, global_stop };

struct dut : sc_module {
  sc_in<bool> SC_NAMED(clk), SC_NAMED(rst_bar);
  msg_in<word_t> SC_NAMED(input);
  sc_signal<unsigned> s[3];
  sc_signal<word_t> data[3];
  sc_signal<bool> SC_NAMED(started);
  sc_signal<bool> SC_NAMED(done), SC_NAMED(block), SC_NAMED(reached);
  sc_signal<word_t> SC_NAMED(saved);
  sc_signal<unsigned> SC_NAMED(departed);
  const behavior mode;
  const bool upstream_wait;

  SC_HAS_PROCESS(dut);
  dut(sc_module_name name,behavior b)
    : sc_module(name),mode(b),upstream_wait(b==upstream || b==global_stop) {
#ifndef __SYNTHESIS__
    input.enable_port_access();
#endif
    SC_METHOD(request);
    sensitive << rst_bar << started << s[0] << s[2] << done;
    SC_THREAD(update);
    sensitive << clk.pos();
    reset_signal_is(rst_bar,false);
  }

  void request() {
    const bool at_site=upstream_wait ? s[0].read()==2 : s[2].read()==1;
    input.rdy=rst_bar && started && at_site && !done;
  }

  void update() {
    s[0]=2; s[1]=upstream_wait ? 0 : 1; s[2]=upstream_wait ? 1 : 0;
    data[0]=23; data[1]=upstream_wait ? 0 : 12; data[2]=upstream_wait ? 12 : 0;
    started=false;
    done=false; saved=0; block=false; reached=false; departed=0;
    wait();
    started=true;
    while (true) {
      wait();
      const bool need=input.rdy.read();
      block=need && !input.vld;
      if (need && input.vld) { done=true; saved=input.dat.read(); }
      const bool downstream_complete=upstream_wait || s[2].read()!=1 || done;
      const bool upstream_complete=!upstream_wait || done;
      departed=0;
      if (s[2].read() && downstream_complete && mode!=freeze_x &&
          !(mode==global_stop && need)) {
        departed=s[2].read();
        s[2]=0;
      }
      if (s[1].read() && !s[2].read()) {
        s[2]=s[1].read(); s[1]=0;
        data[2]=data[1].read();
      }
      const bool squeeze=block && (mode==compress || mode==new_reach);
      if (s[0].read() && !s[1].read() && upstream_complete &&
          (downstream_complete || squeeze) && mode!=freeze_y) {
        s[1]=s[0].read(); s[0]=0;
        data[1]=data[0].read();
        // The negative control also starts a source-later operation.
        if (mode==new_reach) reached=true;
      }
    }
  }
};
