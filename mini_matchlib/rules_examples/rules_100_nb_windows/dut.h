#pragma once
#include "../rules_common/edge_fifo.h"

// Ordinary nonblocking calls at both ends. One trial takes eight clocks.
// Compare return edges. Serial calls wait internally for a sampled edge.
// Default calls return immediately, so wait explicitly before the call.
struct dut : sc_module {
  sc_in<bool> SC_NAMED(clk), SC_NAMED(rst_bar);
  msg_out<word_t> SC_NAMED(tx);
  msg_in<word_t> SC_NAMED(rx);
  sc_signal<unsigned> SC_NAMED(write_status), SC_NAMED(read_status);
  sc_signal<word_t> SC_NAMED(delivered);

  SC_CTOR(dut) {
    SC_THREAD(writer); sensitive << clk.pos(); reset_signal_is(rst_bar,false);
    SC_THREAD(reader); sensitive << clk.pos(); reset_signal_is(rst_bar,false);
  }

  void writer() {
    tx.reset_push(); write_status=0; wait();
    for (unsigned k=0;k<256;++k) {
      for (unsigned t=0;t<8;++t) {
        const bool issue=t<4 && ((k>>4)&(1u<<t));
#ifdef __SYNTHESIS__
        if (!issue) wait();
#else
        wait();
#endif
        const word_t payload=k*17+t+1;
        const bool ok=issue && tx.push_nb(payload);
        write_status=!issue ? 0 : ok ? 2 : 1;
      }
    }
  }

  void reader() {
    rx.reset_pop(); read_status=0; delivered=0; wait();
    for (unsigned k=0;k<256;++k) {
      for (unsigned t=0;t<8;++t) {
        const bool poll=(t<4 && (k&(1u<<t))) || t==4 || t==5;
#ifdef __SYNTHESIS__
        if (!poll) wait();
#else
        wait();
#endif
        word_t value=0;
        const bool ok=poll && rx.pop_nb(value);
        read_status=!poll ? 0 : ok ? 2 : 1;
        delivered=ok ? value : word_t(0);   // No payload claimed on a miss
      }
    }
  }
};
