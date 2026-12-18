#pragma once
#include "../rules_common/edge_fifo.h"

// L.JointOptionality. Each service block can write its two private
// registers in either order. The choice travels with the completion.
struct dut : sc_module {
  sc_in<bool> SC_NAMED(clk), SC_NAMED(rst_bar);
  msg_in<word_t> SC_NAMED(x), SC_NAMED(y);
  msg_out<word_t> SC_NAMED(out1);
  msg_channel<word_t> SC_NAMED(left), SC_NAMED(right);
  sc_signal<word_t> SC_NAMED(xlo), SC_NAMED(xhi), SC_NAMED(ylo), SC_NAMED(yhi);
  sc_signal<bool> SC_NAMED(pending);
  const bool u, v, sensitive_order;

  SC_HAS_PROCESS(dut);
  dut(sc_module_name name,bool first,bool second,bool negative)
      : sc_module(name), u(first), v(second), sensitive_order(negative) {
#ifndef __SYNTHESIS__
    left.disable_spawn_in(); left.disable_spawn_out();
    right.disable_spawn_in(); right.disable_spawn_out();
#endif
    SC_THREAD(work_x); sensitive << clk.pos(); reset_signal_is(rst_bar,false);
    SC_THREAD(work_y); sensitive << clk.pos(); reset_signal_is(rst_bar,false);
    SC_METHOD(couple);
    sensitive << pending << left.vld << right.vld;
    SC_THREAD(emit); sensitive << clk.pos(); reset_signal_is(rst_bar,false);
  }

  void work_x() { work(x,xlo,xhi,left,u,false); }
  void work_y() { work(y,ylo,yhi,right,v,true); }

  void work(msg_in<word_t>& input,sc_signal<word_t>& lo,sc_signal<word_t>& hi,
            msg_channel<word_t>& done,bool high_first,bool slower) {
    input.reset_pop();
    lo = 0; hi = 0;
    done.vld = false; done.dat = 0;
    wait();
    const word_t item = input.pop();
    if (slower) wait();
    if (high_first) {
      hi = item & 0xf0; wait();
      lo = item & 0x0f;
    } else {
      lo = item & 0x0f; wait();
      hi = item & 0xf0;
    }
    done.dat = word_t(high_first);
    done.vld = true;
    do { wait(); } while (!done.rdy);
    done.vld = false;
  }

  void couple() {
    left.rdy = pending && right.vld;
    right.rdy = pending && left.vld;
  }

  void emit() {
    out1.reset_push(); pending = false;
    wait();
    pending = true;
    do { wait(); } while (!(left.vld && left.rdy && right.vld && right.rdy));
    pending = false;
    const bool reverse = sensitive_order && left.dat.read()!=0 && right.dat.read()!=0;
    const word_t tag1 = xlo.read() | xhi.read();
    const word_t tag2 = 0x80 | ylo.read() | yhi.read();
    out1.push(reverse ? tag2 : tag1);
    out1.push(reverse ? tag1 : tag2);
  }
};
