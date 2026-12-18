#pragma once
#include "../rules_common/edge_fifo.h"

// The same channel uses ordinary nonblocking library calls in both
// epochs. The stimulus program survives reset, the ports do not.
struct dut : sc_module {
  sc_in<bool> SC_NAMED(clk), SC_NAMED(rst_bar);
  msg_out<word_t> SC_NAMED(tx);
  msg_in<word_t> SC_NAMED(rx);
  sc_signal<unsigned> SC_NAMED(write_status), SC_NAMED(read_status);
  sc_signal<word_t> SC_NAMED(value);
  const unsigned old_count, fresh;
  const bool take_old;
  unsigned writer_starts=0, reader_starts=0;

  SC_HAS_PROCESS(dut);
  dut(sc_module_name name,unsigned n,bool poll,unsigned next)
    : sc_module(name),old_count(n),fresh(next),take_old(poll) {
    SC_THREAD(writer); sensitive << clk.pos(); reset_signal_is(rst_bar,false);
    SC_THREAD(reader); sensitive << clk.pos(); reset_signal_is(rst_bar,false);
  }

  void writer() {
    tx.reset_push(); write_status=0; wait();
    const bool old=++writer_starts==1;
    for (unsigned t=1;;++t) {
      const bool attempt=old ? t<=old_count : t==3;
#ifdef __SYNTHESIS__
      if (!attempt) wait();
#else
      wait();
#endif
      const bool ok=attempt && tx.push_nb(old ? 48+t : fresh);
      write_status=attempt ? (ok ? 2 : 1) : 0;
    }
  }

  void reader() {
    rx.reset_pop(); read_status=0; value=0; wait();
    const bool old=++reader_starts==1;
    for (unsigned t=1;;++t) {
      const bool poll=old ? take_old && t==2 : t<=6;
#ifdef __SYNTHESIS__
      if (!poll) wait();
#else
      wait();
#endif
      word_t x=0;
      const bool ok=poll && rx.pop_nb(x);
      read_status=poll ? (ok ? 2 : 1) : 0;
      value=ok ? x : word_t(0);
    }
  }
};
