#include "dut.h"
#include "../rules_common/sim.h"
#include <vector>

// A comparison ledger, separate from the DUT. Each element is one whole
// observation, and its one-based position is the emission ordinal.
struct Ledger {
  std::vector<unsigned> values;
  bool observe(unsigned value, bool locked = false, bool fresh = false) {
    if (!locked && !fresh && !values.empty() && values.back() == value) return false;
    values.push_back(value);
    return true;
  }
};

struct Top : sc_module {
  sc_in<bool> SC_NAMED(clk);
  sc_in<bool> SC_NAMED(rst_bar);
  dut SC_NAMED(dut1);
  msg_channel<word_t> SC_NAMED(result);
  bool checked = false, received = false;

  SC_CTOR(Top) {
    dut1.clk(clk); dut1.rst_bar(rst_bar); dut1.out1(result);
    SC_THREAD(resp);
    sensitive << clk.pos();
    reset_signal_is(rst_bar, false);
    SC_THREAD(monitor);
    sensitive << clk.pos();
    reset_signal_is(rst_bar, false);
  }

  void resp() {
    result.reset_pop();
    wait();
    check(result.pop() == 3, "later Push used the wrong sample");
    received = true;
  }

  void monitor() {
    wait();
    wait();
    Ledger narrow, wide, locked, triggered;
    const unsigned expected[][4] = {
      {1,2,3,1}, {4,5,9,1}, {4,5,9,1}, {4,5,9,1}, {250,9,3,1}
    };
    std::cout << "edge   (a,b,z,p)   emitted ordinals: p  (z,p)  locked-p  fresh-p\n";
    for (int edge=1; edge<=5; ++edge) {
      // A single pre-update sample feeds every observer.
      const unsigned a = dut1.a_q.read().to_uint(), b = dut1.b_q.read().to_uint();
      const unsigned z = dut1.z.read().to_uint(), p = dut1.p.read();
      const unsigned* ref = expected[edge-1];
      check(a == ref[0] && b == ref[1] && z == ref[2] && p == ref[3],
            "wrong settled registered snapshot");
      const bool n = narrow.observe(p);
      const bool w = wide.observe((z << 1) | p);
      const bool l = locked.observe(p, true);
      const bool f = triggered.observe(p, false, edge == 4);
      check(n == (edge == 1), "unexpected narrow emission");
      check(w == (edge == 1 || edge == 2 || edge == 5), "wrong wide emission");
      check(l && locked.values.size() == unsigned(edge), "missing locked emission");
      check(f == (edge == 1 || edge == 4), "fresh-record trigger mishandled");
      std::cout << "  " << edge << "    (" << a << "," << b << "," << z << "," << p
                << ")           " << ordinal(narrow,n) << "     " << ordinal(wide,w)
                << "        " << ordinal(locked,l) << "         " << ordinal(triggered,f) << "\n";

      check(fire(result) == (edge == 4), "wrong retained Push timing");
      if (fire(result)) check(result.dat.read() == 3, "recomputed instead of retaining 3");
      wait(100, SC_PS);
      check(dut1.saved.read() == 3, "consumer failed to preserve its original operand");
      if (edge == 1)
        check(dut1.a_q.read() == 4 && dut1.b_q.read() == 5 && dut1.z.read() == 9,
              "registers or new sum did not settle after edge 1");
      wait();
    }
    check(wide.values == std::vector<unsigned>({7,19,7}), "wrong packed observation history");
    checked = true;
  }

  static std::string ordinal(const Ledger& q, bool emit) {
    return emit ? std::to_string(q.values.size()) : "-";
  }

  void trace(sc_trace_file *tf) {
    sc_trace(tf, dut1.a_q, "a_q"); sc_trace(tf, dut1.b_q, "b_q");
    sc_trace(tf, dut1.z, "z"); sc_trace(tf, dut1.p, "p");
    sc_trace(tf, dut1.saved, "saved");
    trace_bus(tf, result, "result");
  }
};

int sc_main(int argc, char **argv) {
  simulation sim(argc, argv);
  Top top("top");
  sim.bind(top);
  sim.start();
  sc_start(10, SC_NS);
  return sim.result(top.checked && top.received);
}
