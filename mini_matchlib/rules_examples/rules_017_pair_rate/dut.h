#pragma once
#include "../rules_common/staging.h"

using pair_t = sc_uint<16>;
const unsigned count_pairs = 6;

// Appendix Q, stages 3 and 4. Earlier stages belong to the two input
// channels. After the join the pair belongs to this process.
struct dut : sc_module {
  sc_in<bool> SC_NAMED(clk);
  sc_in<bool> SC_NAMED(rst_bar);
  msg_in<word_t> SC_NAMED(a), SC_NAMED(b);
  msg_out<pair_t> SC_NAMED(out1);
  sc_signal<unsigned> SC_NAMED(request); // 0 idle, otherwise j+1

  SC_CTOR(dut) {
#ifndef __SYNTHESIS__
    a.enable_port_access(); b.enable_port_access();
#endif
    SC_METHOD(couple);
    sensitive << request << a.vld << b.vld;
    SC_THREAD(run);
    sensitive << clk.pos();
    reset_signal_is(rst_bar,false);
  }

  void couple() {
    a.rdy = request.read()!=0 && b.vld;
    b.rdy = request.read()!=0 && a.vld;
  }

  void run() {
    out1.reset_push();
    request = 0;
    wait();
    wait(3);   // Fixed initialization, independent of arrivals.
    for (unsigned j=0; j<count_pairs; ++j) {
      request = j+1;
      do { wait(); } while (!(a.vld && a.rdy && b.vld && b.rdy));
      request = 0;
      pair_t pair;
      pair.range(15,8) = a.dat.read();
      pair.range(7,0) = b.dat.read();
      out1.push(pair);
    }
  }
};
