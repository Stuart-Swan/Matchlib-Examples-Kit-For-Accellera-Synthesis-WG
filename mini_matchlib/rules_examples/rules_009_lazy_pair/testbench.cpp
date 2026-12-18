#include "dut.h"
#include "../rules_common/sim.h"

// Identical source producer and group for both channel organizations.
struct Top : sc_module {
  sc_in<bool> SC_NAMED(clk);
  sc_in<bool> SC_NAMED(rst_bar);
  edge_fifo<> SC_NAMED(c);
  edge_fifo<> SC_NAMED(e);
  msg_channel<word_t> SC_NAMED(put_c);
  msg_channel<word_t> SC_NAMED(put_e);
  msg_channel<word_t> SC_NAMED(head_c);
  msg_channel<word_t> SC_NAMED(head_e);
  sc_signal<unsigned> SC_NAMED(returned);
  dut group;
  bool checked = false;
  int b_edge = 0, x_edge = 0, pair_edge = 0;

  SC_HAS_PROCESS(Top);
  Top(sc_module_name name, bool staged) : sc_module(name), group("group",staged) {
    c.clk(clk); c.rst_bar(rst_bar); c.put(put_c); c.get(head_c);
    e.clk(clk); e.rst_bar(rst_bar); e.put(put_e); e.get(head_e);
    group.clk(clk); group.rst_bar(rst_bar);
    group.head_c(head_c); group.head_e(head_e);
    SC_THREAD(producer);
    sensitive << clk.pos();
    reset_signal_is(rst_bar, false);
    SC_THREAD(monitor);
    sensitive << clk.pos();
    reset_signal_is(rst_bar, false);
  }

  void producer() {
    put_c.reset_push();
    put_e.reset_push();
    returned = 0;
    wait();
    put_c.push(11);  // a
    returned = 1;
    put_c.push(22);  // b
    returned = 2;
    put_e.push(77);  // x
    returned = 3;
  }

  void monitor() {
    wait();
    wait();
    const bool staged = group.staged;
#ifdef __SYNTHESIS__
    const int expect_b = staged ? 4 : 0;
    const int expect_x = staged ? 5 : 0;
    const int expect_pair = staged ? 6 : 0;
#else
    // DIRECT_PORT can return from the b call before b crosses the pins.
    const int expect_b = 4;
    const int expect_x = 2;
    const int expect_pair = staged ? 5 : 3;
#endif
    int admitted = 0, drained = 0;
    for (int t=1; t<=10; ++t) {
      const bool read_c = group.c_vld && group.c_rdy;
      const bool read_e = fire(head_e);
      const bool request = group.pending.read();
      check(request == (t>=3 && (!expect_pair || t<=expect_pair)), "wrong demand lifetime");
      check(read_c == read_e, "partial retirement of the atomic pair");
      check(read_c == (t==expect_pair), "wrong joint retirement cycle");
      check(fire(put_c) == (t==1 || t==expect_b), "wrong c admission");
      check(fire(put_e) == (t==expect_x), "wrong e admission");
      if (t>=2 && (!expect_b || t<=expect_b))
        check(put_c.vld && put_c.dat.read()==22, "b did not remain offered");
      if (fire(put_c)) {
        check(put_c.dat.read()==(admitted ? 22 : 11), "wrong c payload");
        if (admitted) b_edge = t;
        ++admitted;
      }
      if (fire(put_e)) {
        check(put_e.dat.read()==77, "wrong x payload");
        x_edge = t;
      }
      check(fire(head_c) == (staged ? t==3 : read_c), "unexpected ingress release");
      check(group.move.read() == (staged && t==4), "unexpected second hop");
      if (staged && fire(head_c))
        check(request && head_c.dat.read()==11, "staged an item without its demand");
      if (group.move)
        check(request && group.first.read()==11, "incorrect staged owner");
      if (read_c) {
        ++drained;
        pair_edge = t;
        check(group.c_dat.read()==11 && head_e.dat.read()==77, "wrong pair");
      }
      // The expected stalled control requires this entire wait cycle.
      if (!expect_pair && t>=3)
        check(request && head_c.vld && head_c.dat.read()==11 && !head_e.vld &&
              !put_e.vld && !put_c.rdy && returned.read()==1, "serial wait cycle broken");

      wait(100, SC_PS);
      const int held = group.first_valid.read() + group.last_valid.read();
      check(held<=1 && int(c.used.read())+held==admitted-drained, "bad lazy inventory");
      check(group.retired.read()==(drained==1), "lost or repeated group result");
      if (staged && t==4)
        check(group.last_valid && group.last.read()==11 && c.used.read()==1 &&
              c.data[0].read()==22, "a and b must occupy distinct locations");
      wait();
    }
    check(c.used.read()==1 && c.data[0].read()==(expect_pair ? 22 : 11), "wrong final c head");
    check(!e.used.read(), "unexpected e residue");
    if (expect_pair)
      check(group.value_c.read()==11 && group.value_e.read()==77 && returned.read()==3,
            "missing caller result");
    checked = true;
  }

  void report() const {
    std::cout << name() << "   b admission=" << b_edge << "   x admission=" << x_edge
              << "   pair retirement=" << pair_edge
              << (pair_edge ? "   (a,x)=(11,77)" : "   expected blocked state through edge 10")
              << "\n";
  }

  void trace(sc_trace_file *tf) {
    const std::string p = std::string(name()) + ".";
    trace_bus(tf, put_c, p+"put_c"); trace_bus(tf, put_e, p+"put_e");
    trace_bus(tf, head_c, p+"head_c"); trace_bus(tf, head_e, p+"head_e");
    sc_trace(tf, group.c_vld, p+"terminal.vld");
    sc_trace(tf, group.c_rdy, p+"terminal.rdy");
    sc_trace(tf, group.c_dat, p+"terminal.dat");
    sc_trace(tf, group.pending, p+"pending");
    sc_trace(tf, group.first_valid, p+"first_valid");
    sc_trace(tf, group.first, p+"first");
    sc_trace(tf, group.move, p+"move");
    sc_trace(tf, group.retired, p+"retired");
    sc_trace(tf, returned, p+"returned");
  }
};

int sc_main(int argc, char **argv) {
  simulation sim(argc, argv);
  Top staged("staged",true), plain("plain",false);
  sim.bind(staged); sim.bind(plain);
  sim.start();
  sc_start(14, SC_NS);
  std::cout << "Edges (0 means no transfer)\n";
  staged.report(); plain.report();
  return sim.result(staged.checked && plain.checked);
}
