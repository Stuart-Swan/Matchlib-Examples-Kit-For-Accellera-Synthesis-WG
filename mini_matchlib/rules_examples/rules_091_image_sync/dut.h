#pragma once
#include "../rules_common/edge_fifo.h"

// Small two-lane version of the Direct Inputs example. One joint input
// transfer per pixel. No next-frame admission while at the barrier.
struct dut : sc_module {
  sc_in<bool> SC_NAMED(clk), SC_NAMED(rst_bar);
  sc_in<word_t> SC_NAMED(rows), SC_NAMED(cols), SC_NAMED(wx), SC_NAMED(wy), SC_NAMED(limit);
  sync_in<> SC_NAMED(frame);
  msg_in<word_t> SC_NAMED(x), SC_NAMED(y);
  msg_out<sc_uint<16>> SC_NAMED(out);
  sc_signal<bool> SC_NAMED(reading);
  sc_signal<unsigned> SC_NAMED(epoch), SC_NAMED(root);

  SC_CTOR(dut) {
#ifndef __SYNTHESIS__
    x.enable_port_access(); y.enable_port_access(); out.enable_port_access();
#endif
    SC_METHOD(join); sensitive << reading << x.vld << y.vld;
    SC_THREAD(run); sensitive << clk.pos(); reset_signal_is(rst_bar,false);
  }

  void join() {
    x.rdy=reading.read() && y.vld.read();
    y.rdy=reading.read() && x.vld.read();
  }

  static unsigned isqrt(unsigned sum) {
    unsigned v=0;
    for (unsigned bit=256; bit; bit>>=1) {
      const unsigned t=v|bit;
      if (t*t<=sum) v=t;
    }
    return v;
  }

  void run() {
    frame.reset_pop(); reading=false; out.vld=false; out.dat=0;
    epoch=0; root=0;
    wait();
    for (unsigned f=1;f<=3;++f) {
      frame.sync();
      epoch=f;
      for (unsigned i=0;i<rows.read().to_uint();++i)
        for (unsigned j=0;j<cols.read().to_uint();++j) {
          reading=true;
          do { wait(); } while (!(x.vld.read() && y.vld.read()));
          const unsigned total=x.dat.read().to_uint()*wx.read().to_uint()
                              +y.dat.read().to_uint()*wy.read().to_uint();
          reading=false;
          const unsigned r=isqrt(total);
          root=r;
          if (r>limit.read().to_uint()) {
            out.dat=r; out.vld=true;
            do { wait(); } while (!out.rdy.read());
            out.vld=false;
          }
        }
    }
  }
};
