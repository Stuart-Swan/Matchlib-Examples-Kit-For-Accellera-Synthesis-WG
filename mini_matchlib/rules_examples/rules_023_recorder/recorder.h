#pragma once
#include "dut.h"

using record_t = sc_uint<16>;

// Appendix L, "Example recorder check". The tap can only read the bus.
// There is one sampling register in front of an N-entry replay queue.
template<unsigned N>
struct recorder : sc_module {
  sc_in<bool> SC_NAMED(clk), SC_NAMED(rst_bar), SC_NAMED(ready);
  sc_in<bool> SC_NAMED(vld), SC_NAMED(rdy);
  sc_in<word_t> SC_NAMED(dat);
  sc_signal<unsigned> SC_NAMED(captures), SC_NAMED(replays), SC_NAMED(used);
  sc_signal<bool> SC_NAMED(occupied), SC_NAMED(overflow);
  sc_signal<record_t> SC_NAMED(sample);
  sc_signal<record_t> q[N];
  const bool alias;

  SC_HAS_PROCESS(recorder);
  recorder(sc_module_name name,bool corrupt=false) : sc_module(name), alias(corrupt) {
    SC_THREAD(run);
    sensitive << clk.pos();
    reset_signal_is(rst_bar,false);
  }

  void run() {
    captures = 0; replays = 0; used = 0;
    occupied = false; overflow = false; sample = 0;
    for (unsigned i=0; i<N; ++i) q[i] = 0;
    wait();
    while (true) {
      // Replay consumes the old head. Append the old sample next.
      unsigned n = used.read();
      if (n && ready) {
        for (unsigned i=1; i<n; ++i) q[i-1] = q[i].read();
        --n;
        replays = replays.read()+1;
      }
      bool busy = occupied.read();
      if (busy && n<N) {
        q[n++] = sample.read();
        busy = false;
      }
      if (vld && rdy) {
        const unsigned j = captures.read();
        captures = j+1;             // Includes a capture that cannot fit.
        if (busy) overflow = true;  // Drop and flag. Never stall the bus.
        else {
          // The key contains generation and two low sequence bits.
          // The negative control aliases occurrence 4 to occurrence 0.
          const unsigned key = alias && j==4 ? j%4 : j;
          sample = (key<<8) | dat.read().to_uint();
          busy = true;
        }
      }
      occupied = busy;
      used = n;
      wait();
    }
  }
};
