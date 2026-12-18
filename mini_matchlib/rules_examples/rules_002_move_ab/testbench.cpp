#include "dut.h"
#include "../rules_common/sim.h"
#include <vector>

// Positive values denote admissions and negative values denote deliveries.
// The test tokens are nonzero. The two switches act at different projections.
struct View {
  bool keep_pop_in_sigma, keep_pop_in_dut;
  std::vector<int> sigma, dut_log;

  View(bool s, bool d) : keep_pop_in_sigma(s), keep_pop_in_dut(d) {}
  void observe(int event) {
    if (event < 0 && !keep_pop_in_sigma) return;
    sigma.push_back(event);
    if (event > 0 || keep_pop_in_dut) dut_log.push_back(event);
  }
};

// Run the guide's single-word case and both capacity choices with two words.
template<unsigned Depth>
struct Top : sc_module {
  sc_in<bool> SC_NAMED(clk);
  sc_in<bool> SC_NAMED(rst_bar);
  dut<Depth> SC_NAMED(dut1);
  const int words;
  bool checked = false, received = false;

  SC_HAS_PROCESS(Top);
  Top(sc_module_name name, int count) : sc_module(name), words(count) {
    dut1.clk(clk); dut1.rst_bar(rst_bar);
    SC_THREAD(stim);
    sensitive << clk.pos();
    reset_signal_is(rst_bar, false);
    SC_THREAD(resp);
    sensitive << clk.pos();
    reset_signal_is(rst_bar, false);
    SC_THREAD(monitor);
    sensitive << clk.pos();
    reset_signal_is(rst_bar, false);
  }

  void stim() {
    dut1.in1.reset_push();
    wait();
    dut1.in1.push(11);
    if (words == 2) dut1.in1.push(22);
  }

  void resp() {
    dut1.out1.reset_pop();
    wait();
    for (int i = 1; i <= words; ++i)
      check(dut1.out1.pop() == 11*i, "wrong response or FIFO order");
    received = true;
  }

  void monitor() {
    wait();
    wait();
    int pushes = 0, moves = 0, pops = 0;
    bool rejected_a_only = false;
    // The same observed pins feed three views of one execution. Counts of
    // selected events never drive the FIFO or the operational balance.
    View full(true, true), hide_dut(true, false), hide_sigma(false, true);
    View* views[] = {&full, &hide_dut, &hide_sigma};
    for (int edge = 1; edge <= 6; ++edge) {
      const bool push = fire(dut1.in1);
      const bool move = fire(dut1.move);
      const bool pop = fire(dut1.out1);
      const bool second = words == 2;
      check(push == (edge == 1 || (second && edge == (Depth == 1 ? 3 : 2))),
            "admission used the wrong space test");
      check(move == (edge == 2 || (second && edge == 4)), "wrong internal move");
      check(pop == (edge == 3 || (second && edge == 5)), "wrong delivery");
      if (edge == 2 && second)
        check(dut1.in1.vld && dut1.in1.dat.read() == 22, "word 22 not offered");
      if (push) {
        const int value = dut1.in1.dat.read().to_int();
        ++pushes;
        check(value == 11*pushes, "wrong admission");
        for (auto v : views) v->observe(value);
      }
      if (move) {
        ++moves;
        check(dut1.move.dat.read() == 11*moves, "wrong moved token");
      }
      if (pop) {
        const int value = dut1.out1.dat.read().to_int();
        ++pops;
        check(value == 11*pops, "wrong delivered token");
        for (auto v : views) v->observe(-value);
      }

      // Count boundary events independently of the FIFO state, then compare
      // with the settled registers after the edge. MoveAB has no outer event.
      wait(100, SC_PS);
      const int a = dut1.a.used.read(), b = dut1.b.used.read();
      const int balance = pushes - pops;
      check(a == pushes - moves && b == moves - pops, "wrong local balance");
      check(a + b == balance, "wrong outer balance");
      if (words == 1 && edge <= 3)
        check(balance == (edge < 3 ? 1 : 0), "expected 1, 1, 0");
      if (edge == 2 && a != balance) rejected_a_only = true;
      if (push || move || pop)
        std::cout << name() << " edge " << edge << (push ? " Push" : "")
                  << (move ? " MoveAB" : "") << (pop ? " Pop" : "")
                  << "   (a,b)=(" << a << "," << b << ")   outer=" << balance << "\n";
      wait();
    }
    check(rejected_a_only, "counting only a should fail on edge 2");
    check(pushes == words && moves == words && pops == words, "incomplete history");
    if (words == 1) {
      const std::vector<int> both{11, -11}, admission{11};
      check(full.sigma == both && full.dut_log == both, "missing full history");
      check(hide_dut.sigma == both && hide_dut.dut_log == admission, "bad DUT filter");
      check(hide_sigma.sigma == admission && hide_sigma.dut_log == admission, "bad Sigma filter");
    }
    checked = true;
  }

  void trace(sc_trace_file *tf) {
    const std::string p = std::string(name()) + ".";
    trace_bus(tf, dut1.in1, p+"admit");
    trace_bus(tf, dut1.move, p+"move");
    trace_bus(tf, dut1.out1, p+"deliver");
    sc_trace(tf, dut1.a.used, p+"used_a");
    sc_trace(tf, dut1.b.used, p+"used_b");
  }
};

int sc_main(int argc, char **argv) {
  simulation sim(argc, argv);
  Top<1> one("one_word", 1), narrow("depth_1", 2);
  Top<2> wide("depth_2", 2);
  sim.bind(one); sim.bind(narrow); sim.bind(wide);
  sim.start();
  sc_start(12, SC_NS);
  return sim.result(one.checked && narrow.checked && wide.checked &&
                    one.received && narrow.received && wide.received);
}
