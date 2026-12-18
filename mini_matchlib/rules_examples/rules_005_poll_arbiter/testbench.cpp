#include "dut.h"
#include "../rules_common/sim.h"
#include <iomanip>

// Inputs and expected results transcribed from the four rows of Appendix L.
// Only first, push_a and inject drive the experiment.
struct Row {
  int first, push_a;
  bool inject;
  bool second_hit;
  int pop_a, decision;
  unsigned winner;
};

struct Top : sc_module {
  sc_in<bool> SC_NAMED(clk);
  sc_in<bool> SC_NAMED(rst_bar);
  msg_channel<word_t> SC_NAMED(send_a);
  msg_channel<word_t> SC_NAMED(send_b);
  msg_channel<word_t> SC_NAMED(head_a);
  msg_channel<word_t> SC_NAMED(poll_a);
  msg_channel<word_t> SC_NAMED(poll_b);
  edge_fifo<> SC_NAMED(fifo_a);
  edge_fifo<> SC_NAMED(fifo_b);
  sc_signal<bool> SC_NAMED(mask);
  const Row row;
  dut arb;
  bool checked = false;
  int pushed = 0, took_b = 0, took_a = 0, decided = 0;
  int illegal_edge = 0;
  unsigned winner = 0;
  bool second_hit = false;

  SC_HAS_PROCESS(Top);
  Top(sc_module_name name, Row r) : sc_module(name), row(r), arb("arb", r.first) {
    fifo_a.clk(clk); fifo_a.rst_bar(rst_bar);
    fifo_b.clk(clk); fifo_b.rst_bar(rst_bar);
    fifo_a.put(send_a); fifo_a.get(head_a);
    fifo_b.put(send_b); fifo_b.get(poll_b);
    arb.clk(clk); arb.rst_bar(rst_bar);
    arb.a(poll_a); arb.b(poll_b);
#ifndef __SYNTHESIS__
    head_a.disable_spawn_in();
    poll_a.disable_spawn_out();
#endif
    SC_METHOD(link_a);
    sensitive << head_a.vld << head_a.dat << poll_a.rdy << mask;
    SC_THREAD(producer_a);
    sensitive << clk.pos();
    reset_signal_is(rst_bar, false);
    SC_THREAD(producer_b);
    sensitive << clk.pos();
    reset_signal_is(rst_bar, false);
    SC_THREAD(inject_fault);
    sensitive << clk.pos();
    reset_signal_is(rst_bar, false);
    SC_THREAD(monitor);
    sensitive << clk.pos();
    reset_signal_is(rst_bar, false);
  }

  void producer_a() {
    send_a.reset_push();
    wait();
    wait(row.push_a - 1);
    send_a.push(0xa1);
  }

  void producer_b() {
    send_b.reset_push();
    wait();
    wait(row.first - 2); // Enter B one edge before the first poll.
    send_b.push(0xb2);
  }

  // Deliberately corrupt the fourth trial for exactly the second poll.
  // Hold the real head in place. The DUT computes its own result and grant.
  void inject_fault() {
    mask = false;
    wait();
    if (row.inject) {
      wait(row.first);
      mask = true;
      wait();
      mask = false;
    }
  }

  void link_a() {
    poll_a.dat = head_a.dat.read();
    poll_a.vld = head_a.vld.read() && !mask.read();
    head_a.rdy = poll_a.rdy.read() && !mask.read();
  }

  void monitor() {
    wait();
    wait();
    unsigned prev_a = 0, prev_b = 0;
    int violations = 0;
    for (int t = 1; t <= row.first + 3; ++t) {
      // Freeze the REAL FIFO state before the edge, upstream of the injector.
      // The legality test has no input from mask, row.inject or the winner.
      const bool old_a = fifo_a.used.read() != 0;
      const bool old_b = fifo_b.used.read() != 0;
      const bool had_a = arb.full_a.read(), had_b = arb.full_b.read();
      const bool pop_a = fire(head_a), pop_b = fire(poll_b);
      check(fire(send_a) == (t == row.push_a), "wrong A admission");
      check(fire(send_b) == (t == row.first - 1), "wrong B admission");
      if (fire(send_a)) pushed = t;
      check(pop_a == fire(poll_a), "transfer lost at A adapter");
      if (pop_a) took_a = t;
      if (pop_b) took_b = t;
      wait(100, SC_PS);

      const bool try_a = t >= row.first && !had_a;
      const bool try_b = t >= row.first && !had_b;
      check(arb.tries_a.read() == prev_a + try_a, "wrong A poll count");
      check(arb.tries_b.read() == prev_b + try_b, "wrong B poll count");
      prev_a = arb.tries_a.read();
      prev_b = arb.tries_b.read();
      const bool hit_a = !had_a && arb.full_a.read();
      const bool hit_b = !had_b && arb.full_b.read();
      check(hit_a == pop_a && hit_b == pop_b, "call and FIFO transfer disagree");
      check(hit_b == (try_b && old_b), "invalid B decision");
      if (hit_a != (try_a && old_a)) {
        ++violations;
        illegal_edge = t;
      }
      if (t == row.first + 1) second_hit = hit_a;
      if (!decided && arb.grant.read()) {
        decided = t;
        winner = arb.grant.read();
        check(winner == (had_a ? 1u : had_b ? 2u : 0u), "grant used a current poll");
      }
      wait();
    }
    check(took_b == row.first && took_a == row.pop_a && took_b < took_a, "wrong Pop order or time");
    check(second_hit == row.second_hit && decided == row.decision && winner == row.winner,
          "Appendix L row mismatch");
    check(arb.word_a.read() == 0xa1 && arb.word_b.read() == 0xb2, "wrong payload");
    check(violations == (row.inject ? 1 : 0) && illegal_edge == (row.inject ? 13 : 0),
          "legality check did not isolate the false poll");
    checked = true;
  }

  void report() const {
    std::cout << std::left << std::setw(16) << name() << std::right << std::setw(5) << took_b
              << std::setw(7) << pushed << std::setw(9) << (second_hit ? "hit" : "miss")
              << std::setw(6) << took_a << std::setw(8) << decided << std::setw(7)
              << (winner == 1 ? "A" : "B")
              << (illegal_edge ? "   REJECT at " + std::to_string(illegal_edge) + " (expected)" : "   legal polls") << "\n";
  }

  void trace(sc_trace_file *tf) {
    const std::string p = std::string(name()) + ".";
    trace_bus(tf, send_a, p+"push_a"); trace_bus(tf, send_b, p+"push_b");
    trace_bus(tf, head_a, p+"real_a"); trace_bus(tf, poll_a, p+"poll_a");
    trace_bus(tf, poll_b, p+"poll_b");
    sc_trace(tf, mask, p+"mask");
    sc_trace(tf, arb.tries_a, p+"tries_a"); sc_trace(tf, arb.tries_b, p+"tries_b");
    sc_trace(tf, arb.full_a, p+"full_a"); sc_trace(tf, arb.full_b, p+"full_b");
    sc_trace(tf, arb.grant, p+"grant");
  }
};

int sc_main(int argc, char **argv) {
  simulation sim(argc, argv);
  //                     first  pushA  inject   hit2   popA  grant  winner
  Top target("rtl_timing", { 8,    9,  false,  false,  10,   10,     2});
  Top early ("early",      {12,   12,  false,  true,   13,   14,     1});
  Top late  ("delayed",    {12,   13,  false,  false,  14,   14,     2});
  Top bad   ("masked",     {12,   12,  true,   false,  14,   14,     2});
  sim.bind(target); sim.bind(early); sim.bind(late); sim.bind(bad);
  sim.start();
  sc_start(20, SC_NS);
  std::cout << "SystemC case     PopB  PushA  A poll2  PopA   grant  wins   legality\n";
  target.report(); early.report(); late.report(); bad.report();
  return sim.result(target.checked && early.checked && late.checked && bad.checked);
}
