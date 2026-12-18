#pragma once
#include "edge_fifo.h"
#include <iostream>
#include <string>

// Testbench helpers only. The golden traces live in the individual examples.
inline void check(bool ok, const char *what) {
  if (!ok) SC_REPORT_ERROR("check", what);
}

template<class T>
bool fire(const msg_channel<T>& c) { return c.vld.read() && c.rdy.read(); }

template<class T>
void trace_bus(sc_trace_file *tf, const msg_channel<T>& c, const std::string& name) {
  sc_trace(tf, c.vld, name + ".vld");
  sc_trace(tf, c.rdy, name + ".rdy");
  sc_trace(tf, c.dat, name + ".dat");
}

// Clock rises on integral ns. First launch at 6 ns, example edge 1 at 7 ns.
struct simulation {
  sc_clock clk{"clk", 1, SC_NS};
  sc_signal<bool> rst_bar{"rst_bar"};
  sc_trace_file *tf = nullptr;

  simulation(int argc, char **argv) {
    sc_report_handler::set_actions(SC_ERROR, SC_DISPLAY);
#ifdef __SYNTHESIS__
    std::cout << "Policy S ports (CATAPULT_VIEW)\n";
#else
    std::cout << "Throughput-accurate ports (DIRECT_PORT)\n";
#endif
    if (argc == 2) {
      tf = sc_create_vcd_trace_file(argv[1]);
      sc_trace(tf, clk, "clk");
      sc_trace(tf, rst_bar, "rst_bar");
    }
  }

  template<class T>
  void bind(T& top) {
    top.clk(clk);
    top.rst_bar(rst_bar);
    if (tf) top.trace(tf);
  }

  void start() {
    rst_bar = false;
    sc_start(5500, SC_PS);
    rst_bar = true;
  }

  int result(bool completed) {
    if (tf) sc_close_vcd_trace_file(tf);
    check(completed, "incomplete test at the end of the bounded run");
    const bool ok = completed && !sc_report_handler::get_count(SC_ERROR);
    std::cout << (ok ? "Simulation PASSED" : "Simulation FAILED") << std::endl;
    return ok ? 0 : 1;
  }
};
