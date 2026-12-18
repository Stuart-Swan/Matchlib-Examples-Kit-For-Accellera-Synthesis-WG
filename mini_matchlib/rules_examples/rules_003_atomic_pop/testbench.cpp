#include "dut.h"
#include "../rules_common/sim.h"

struct Top : sc_module {
  sc_in<bool> SC_NAMED(clk);
  sc_in<bool> SC_NAMED(rst_bar);
  edge_fifo<> SC_NAMED(fifo_a);
  edge_fifo<> SC_NAMED(fifo_b);
  msg_channel<word_t> SC_NAMED(put_a);
  msg_channel<word_t> SC_NAMED(put_b);
  msg_channel<word_t> SC_NAMED(head_a);
  msg_channel<word_t> SC_NAMED(head_b);
  msg_channel<pair_t> SC_NAMED(result);
  sc_signal<bool> SC_NAMED(guard);
  dut SC_NAMED(dut1);
  const int open_edge;
  bool received = false, checked = false;

  SC_HAS_PROCESS(Top);
  Top(sc_module_name name, int first_open) : sc_module(name), open_edge(first_open) {
    fifo_a.clk(clk); fifo_a.rst_bar(rst_bar);
    fifo_b.clk(clk); fifo_b.rst_bar(rst_bar);
    fifo_a.put(put_a); fifo_a.get(head_a);
    fifo_b.put(put_b); fifo_b.get(head_b);
    dut1.clk(clk); dut1.rst_bar(rst_bar); dut1.guard(guard);
    dut1.a(head_a); dut1.b(head_b); dut1.result(result);

    SC_THREAD(producer_a);
    sensitive << clk.pos();
    reset_signal_is(rst_bar, false);
    SC_THREAD(producer_b);
    sensitive << clk.pos();
    reset_signal_is(rst_bar, false);
    SC_THREAD(gate);
    sensitive << clk.pos();
    reset_signal_is(rst_bar, false);
    SC_THREAD(resp);
    sensitive << clk.pos();
    reset_signal_is(rst_bar, false);
    SC_THREAD(monitor);
    sensitive << clk.pos();
    reset_signal_is(rst_bar, false);
  }

  void producer_a() {
    put_a.reset_push();
    wait();
    put_a.push(0x12);
  }

  void producer_b() {
    put_b.reset_push();
    wait();
    wait(4);  // Independent of A and of the arrival of its head.
    put_b.push(0x34);
  }

  void gate() {
    guard = false;
    wait();
    if (open_edge > 1) wait(open_edge - 1);
    guard = true;
  }

  void resp() {
    result.reset_pop();
    wait();
    check(result.pop() == 0x1234, "incorrect pair");
    received = true;
  }

  void monitor() {
    wait();
    wait();
    const int retire = open_edge > 6 ? open_edge : 6;
    for (int edge = 1; edge <= 10; ++edge) {
      const bool ra = fire(head_a), rb = fire(head_b);
      check(fire(put_a) == (edge == 1), "unexpected Push on a");
      check(fire(put_b) == (edge == 5), "unexpected Push on b");
      check(guard.read() == (edge >= open_edge), "wrong guard timing");
      check(dut1.pending.read() == (edge <= retire), "request lost or started late");
      check(head_a.vld.read() == (edge >= 2 && edge <= retire), "wrong old head a");
      check(head_b.vld.read() == (edge >= 6 && edge <= retire), "wrong old head b");
      if (head_a.vld) check(head_a.dat.read() == 0x12, "head a changed");
      if (head_b.vld) check(head_b.dat.read() == 0x34, "head b changed");
      check(ra == rb, "partial retirement");
      check(ra == (edge == retire), "wrong joint retirement edge");
      check(fire(result) == (edge == retire + 1), "missing, late or extra result");
      if (edge <= retire)
        std::cout << name() << " edge " << edge << "   heads=" << head_a.vld
                  << "," << head_b.vld << "   guard=" << guard
                  << "   reads=" << ra << "," << rb
                  << (fire(put_b) ? "   Push b" : "") << "\n";
      wait();
    }
    check(!fifo_a.used.read() && !fifo_b.used.read(), "FIFO not empty");
    checked = true;
  }

  void trace(sc_trace_file *tf) {
    const std::string p = std::string(name()) + ".";
    trace_bus(tf, put_a, p+"put_a"); trace_bus(tf, put_b, p+"put_b");
    trace_bus(tf, head_a, p+"a"); trace_bus(tf, head_b, p+"b");
    trace_bus(tf, result, p+"result");
    sc_trace(tf, guard, p+"guard");
    sc_trace(tf, dut1.pending, p+"pending");
  }
};

int sc_main(int argc, char **argv) {
  simulation sim(argc, argv);
  Top example("guide", 1), held("held_guard", 8);
  sim.bind(example); sim.bind(held);
  sim.start();
  sc_start(14, SC_NS);
  return sim.result(example.checked && example.received && held.checked && held.received);
}
