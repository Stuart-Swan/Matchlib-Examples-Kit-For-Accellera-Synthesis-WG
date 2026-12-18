#pragma once
#include "sim.h"

// One word addressed by lane. A 16-bit mini_matchlib request carries
// the operation in its upper byte and any write data in the lower byte.
using request_t = sc_uint<16>;
enum operation { idle, write_lo, write_hi, read_lo, read_hi, merge_hi, mirror_hi };

struct split_memory : sc_module {
  sc_in<bool> SC_NAMED(clk), SC_NAMED(rst_bar);
  msg_channel<request_t> SC_NAMED(bus);
  sync_channel<> SC_NAMED(gate);
  sc_signal<request_t> SC_NAMED(ram), SC_NAMED(result), SC_NAMED(retired);
  sc_signal<word_t> SC_NAMED(mirror);

  SC_HAS_PROCESS(split_memory);
  explicit split_memory(sc_module_name name) : sc_module(name) {
#ifndef __SYNTHESIS__
    bus.disable_spawn_in(); bus.disable_spawn_out();
#endif
    SC_THREAD(memory);
    sensitive << clk.pos();
    reset_signal_is(rst_bar,false);
  }

  void request(operation op, unsigned byte=0) {
    bus.vld = op!=idle;
    bus.dat = (unsigned(op)<<8) | byte;
  }

  void memory() {
    ram=0x1234; result=0; mirror=0; retired=0; bus.rdy=false;
    wait();
    bus.rdy=true;
    while (true) {
      wait();
      retired=0;
      if (!fire(bus)) continue;
      const request_t cmd=bus.dat.read();
      const unsigned byte=cmd.to_uint() & 255;
      const unsigned old=ram.read().to_uint(), dst=result.read().to_uint();
      switch (cmd.to_uint()>>8) {
      case write_lo: ram=(old & 0xff00) | byte; break;
      case write_hi: ram=(old & 0xff) | (byte<<8); break;
      case read_lo: result=(dst & 0xff00) | (old & 0xff); break;
      case read_hi: result=(dst & 0xff) | (old & 0xff00); break;
      case merge_hi:  // Fault model. One physical op both writes and forwards.
        ram=(old & 0xff) | (byte<<8);
        result=(dst & 0xff) | (byte<<8);
        break;
      case mirror_hi: mirror=old>>8; break;   // Write-only diagnostic copy.
      default: SC_REPORT_ERROR("memory","unknown operation");
      }
      retired=cmd;
    }
  }

  void trace(sc_trace_file *tf, const std::string& p) {
    trace_bus(tf,bus,p+"request");
    sc_trace(tf,gate.vld,p+"sync_vld"); sc_trace(tf,gate.rdy,p+"sync_rdy");
    sc_trace(tf,ram,p+"ram"); sc_trace(tf,result,p+"result");
    sc_trace(tf,mirror,p+"mirror"); sc_trace(tf,retired,p+"retired");
  }
};
