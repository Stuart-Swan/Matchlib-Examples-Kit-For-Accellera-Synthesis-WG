#pragma once
#include "../rules_common/edge_fifo.h"

// B.OF.Entry. Iterations 1 and 2 are already admitted. Both initial
// stage occurrences are complete. Iteration 2 may owe a Pop on reaching
// the last stage. Control permission for iteration 3 is a separate input.
enum policy { normal, refuse, past_block, on_release };

struct dut : sc_module {
  sc_in<bool> SC_NAMED(clk), SC_NAMED(rst_bar), SC_NAMED(permitted);
  msg_in<word_t> SC_NAMED(in1);
  sc_signal<unsigned> SC_NAMED(front), SC_NAMED(last), SC_NAMED(exit_id);
  sc_signal<bool> SC_NAMED(blocked), SC_NAMED(entered), SC_NAMED(got);
  const bool needs_pop;
  const policy rule;

  SC_HAS_PROCESS(dut);
  dut(sc_module_name name,bool read,policy p) : sc_module(name),needs_pop(read),rule(p) {
#ifndef __SYNTHESIS__
    in1.enable_port_access();
#endif
    SC_METHOD(request);
    sensitive << rst_bar << last << got;
    SC_THREAD(update);
    sensitive << clk.pos();
    reset_signal_is(rst_bar,false);
  }

  void request() {
    in1.rdy=rst_bar && needs_pop && last.read()==2 && !got;
  }

  void update() {
    front=2; last=1; exit_id=0;
    blocked=false; entered=false; got=false;
    wait();
    while (true) {
      wait();
      const bool incomplete=in1.rdy.read();
      const bool commit=incomplete && in1.vld;
      if (commit) got=true;
      blocked=incomplete && !commit;
      exit_id=0;
      if (last.read() && !incomplete) { exit_id=last.read(); last=0; }
      if (front.read() && !last.read()) { last=front.read(); front=0; }

      // This controller uses old room. A legal source launch window
      // cannot be reconstructed retroactively from this edge's commit.
      bool launch=!incomplete && !blocked;
      if (rule==refuse) launch=false;
      if (rule==past_block && blocked) launch=true;
      if (rule==on_release && commit) launch=true;
      if (permitted && !entered && !front.read() && launch) {
        front=3;
        entered=true;
      }
    }
  }
};
