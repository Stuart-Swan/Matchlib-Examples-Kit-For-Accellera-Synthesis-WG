// INSERT_EULA_COPYRIGHT: 2020

#pragma once

#include <mc_connections.h>

#include <ac_shared_array_1D.h>

#include <sc_named.h>

typedef ac_shared_array_1D<ac_int<16>, 128> mem_t;
//typedef ac_shared<ac_int<16> [128]> mem_t;

struct t1 : public sc_module {

  sc_in<bool> SC_NAMED(clk);
  sc_in<bool> SC_NAMED(rst_bar);
  Connections::In<ac_int<16> >  SC_NAMED(in1);
  Connections::SyncOut  SC_NAMED(sync1);

  SC_HAS_PROCESS(t1);

  mem_t& mem;

  t1(sc_module_name nm, mem_t& m) : sc_module(nm), mem(m) 
  {
    SC_THREAD(thread1);
    sensitive << clk.pos();
    async_reset_signal_is(rst_bar, false);
  }

  void thread1() {
    bool ping_pong = false;
    in1.Reset();
    sync1.reset_sync_out();
    wait();                                 // WAIT
#pragma hls_pipeline_init_interval 1
#pragma pipeline_stall_mode flush
    while (1) {
      for (int i=0; i < 8; i++) {
        mem[i + (8 * ping_pong)] = in1.Pop();
      }
      sync1.sync_out(mem);
      ping_pong = !ping_pong;
    }
  }
};

struct t2 : public sc_module {

  sc_in<bool> SC_NAMED(clk);
  sc_in<bool> SC_NAMED(rst_bar);
  Connections::Out<ac_int<16> >  SC_NAMED(out1);
  Connections::SyncIn  SC_NAMED(sync1);

  SC_HAS_PROCESS(t2);

  mem_t& mem;

  t2(sc_module_name nm, mem_t& m) : sc_module(nm), mem(m) 
  {
    SC_THREAD(thread2);
    sensitive << clk.pos();
    async_reset_signal_is(rst_bar, false);
  }

  void thread2() {
    bool ping_pong = false;
    out1.Reset();
    sync1.reset_sync_in();
    wait();                                 // WAIT

#pragma hls_pipeline_init_interval 1
#pragma pipeline_stall_mode flush
    while (1) {
      sync1.sync_in(mem);
      for (int i=0; i < 8; i++) {
        out1.Push(mem[i + (8 * ping_pong)]);
      }
      ping_pong = !ping_pong;
    }
  }
};

SC_MODULE(dut)
{
  sc_in<bool> SC_NAMED(clk);
  sc_in<bool> SC_NAMED(rst_bar);

  Connections::In<ac_int<16> >  SC_NAMED(in1);
  Connections::Out<ac_int<16> > SC_NAMED(out1);

  t1 m1{"m1", mem};
  t2 m2{"m2", mem};

  SC_CTOR(dut) {
    m1.clk(clk);
    m1.rst_bar(rst_bar);
    m1.in1(in1);
    m1.sync1(sync1);

    m2.clk(clk);
    m2.rst_bar(rst_bar);
    m2.out1(out1);
    m2.sync1(sync1);
  }

  private:
  Connections::SyncChannel SC_NAMED(sync1); // memory synchronization between threads
  mem_t mem;
};

