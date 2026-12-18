#pragma once
#include "../rules_common/edge_fifo.h"

using token=sc_uint<16>;                // [occurrence, byte]
using pair_t=sc_uint<32>;               // [short token, long token]
constexpr unsigned latency=5, depth=8;

struct dut : sc_module {
  sc_in<bool> SC_NAMED(clk), SC_NAMED(rst_bar);
  msg_in<token> SC_NAMED(input);
  msg_out<pair_t> SC_NAMED(result);
  msg_channel<token> SC_NAMED(fast), SC_NAMED(slow);
  sc_signal<token> queue[depth], pipe[latency];
  sc_signal<bool> occupied[latency];
  sc_signal<unsigned> SC_NAMED(count);
  sc_signal<token> SC_NAMED(previous);
  sc_signal<bool> SC_NAMED(advance);
  const bool duplicate;

  SC_HAS_PROCESS(dut);
  dut(sc_module_name name,bool fault) : sc_module(name),duplicate(fault) {
#ifndef __SYNTHESIS__
    input.enable_port_access(); result.enable_port_access();
    fast.disable_spawn_out(); fast.disable_spawn_in();
    slow.disable_spawn_out(); slow.disable_spawn_in();
#endif
    SC_METHOD(heads);
    sensitive << count << queue[0] << previous << occupied[latency-1] << pipe[latency-1];
    SC_METHOD(join);
    sensitive << fast.vld << slow.vld << fast.dat << slow.dat << result.rdy;
    SC_METHOD(fork_ready); sensitive << rst_bar << count << slow.vld << slow.rdy;
    SC_THREAD(store); sensitive << clk.pos(); reset_signal_is(rst_bar,false);
  }

  void heads() {
    const token head=queue[0].read();
    fast.vld=count.read()!=0;
    fast.dat=(duplicate && (head>>8)==18) ? previous.read() : head;
    slow.vld=occupied[latency-1].read(); slow.dat=pipe[latency-1].read();
  }

  void join() {
    fast.rdy=slow.vld.read() && result.rdy.read();
    slow.rdy=fast.vld.read() && result.rdy.read();
    result.vld=fast.vld.read() && slow.vld.read();
    pair_t z;
    z.range(31,16)=fast.dat.read(); z.range(15,0)=slow.dat.read();
    result.dat=z;
  }

  void fork_ready() {
    const bool step=!slow.vld.read() || slow.rdy.read();
    advance=step;
    input.rdy=rst_bar.read() && count.read()<depth && step;
  }

  void store() {
    count=0; previous=0;
    for (unsigned j=0;j<depth;++j) queue[j]=0;
    for (unsigned j=0;j<latency;++j) { occupied[j]=false; pipe[j]=0; }
    wait();
    while (true) {
      const bool admit=input.vld.read() && input.rdy.read();
      const unsigned v=input.dat.read().to_uint(), tag=v&0xff00;
      unsigned n=count.read();
      if (fast.vld.read() && fast.rdy.read()) {
        previous=queue[0].read();
        for (unsigned j=1;j<n;++j) queue[j-1]=queue[j].read();
        --n;
      }
      if (admit) { queue[n]=tag | ((v+1)&255); ++n; }
      count=n;
      if (advance.read()) {
        for (unsigned j=latency-1;j>0;--j) {
          occupied[j]=occupied[j-1].read();
          pipe[j]=pipe[j-1].read();
        }
        occupied[0]=admit;
        if (admit) pipe[0]=tag | ((3*v+5)&255);
      }
      wait();
    }
  }
};
