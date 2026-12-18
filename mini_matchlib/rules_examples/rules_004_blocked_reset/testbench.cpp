#include "dut.h"
#include "../rules_common/sim.h"

struct Top : sc_module {
  sc_in<bool> SC_NAMED(clk);
  sc_in<bool> SC_NAMED(rst_bar);
  edge_fifo<> SC_NAMED(c_in);
  edge_fifo<> SC_NAMED(c_out);
  msg_channel<word_t> SC_NAMED(send);
  msg_channel<word_t> SC_NAMED(take);
  msg_channel<word_t> SC_NAMED(offer);
  msg_channel<word_t> SC_NAMED(receive);
  msg_in<word_t> SC_NAMED(sink);
  dut SC_NAMED(p);
  sc_signal<unsigned> SC_NAMED(send_returns);
  bool checked = false;

  SC_CTOR(Top) {
    c_in.clk(clk); c_in.rst_bar(rst_bar);
    c_out.clk(clk); c_out.rst_bar(rst_bar);
    p.clk(clk); p.rst_bar(rst_bar);
    c_in.put(send); c_in.get(take);
    p.in1(take); p.out1(offer);
    c_out.put(offer); c_out.get(receive);
    sink(receive);
#ifndef __SYNTHESIS__
    // This endpoint must never accept a word, including into an input skid.
    sink.enable_port_access();
#endif
    SC_THREAD(producer);
    sensitive << clk.pos();
    reset_signal_is(rst_bar, false);
    SC_THREAD(receiver);
    sensitive << clk.pos();
    reset_signal_is(rst_bar, false);
    // The checker is outside the reset island. Committed history survives.
    SC_THREAD(monitor);
    sensitive << clk.pos();
  }

  void producer() {
    send.reset_push();
    send_returns = 0;
    wait();
    for (unsigned i = 0; i < 4; ++i) {
      send.push(i);
      send_returns = i + 1;
    }
    while (true) wait();
  }

  void receiver() {
    sink.rdy = false;
    while (true) wait();
  }

  static int item(edge_fifo<>& q) {
    return q.used.read() ? q.data[0].read().to_int() : -1;
  }

  void monitor() {
    while (!rst_bar.read()) wait();
    wait();
    // The reference rows are AFTER each edge. -1 denotes invalid.
#ifdef __SYNTHESIS__
    const int in[]   = {0,-1, 1,-1, 2, 2,-1,-1,-1};
    const int held[] = {-1,0,-1, 1, 1, 1,-1,-1,-1};
    const int n_take = 2;
#else
    // With eager calls the pending pin offer of 1 and P's local word
    // separate. Word 2 can leave c_in on edge 6.
    const int in[]   = {0,-1, 1,-1, 2,-1,-1,-1,-1};
    const int held[] = {-1,-1,-1,-1,-1,2,-1,-1,-1};
    const int n_take = 3;
#endif
    int pushes = 0, pops = 0, output_pushes = 0, resets = 0;
    bool was_reset = false;
    std::cout << "edge    c_in    held    c_out   (after edge, -1 = empty)\n";
    for (int edge = 1; edge <= 9; ++edge) {
      const bool reset = !rst_bar.read();
      check(reset == (edge >= 7), "wrong reset edge");
      if (reset && !was_reset) ++resets;
      was_reset = reset;

      // Sample requests and transfers before registered state changes.
      check(!receive.rdy && !fire(receive), "receiver accepted data");
      check(fire(send) == (edge==1 || edge==3 || edge==5), "wrong input Push");
      check(fire(take) == (edge==2 || edge==4 || (n_take==3 && edge==6)), "wrong Pop");
      check(fire(offer) == (edge==3), "wrong output Push");
      if (edge <= 6) {
        check(send.vld && send.dat.read() == pushes, "producer lost or changed word");
        if (edge >= 5) check(offer.vld && offer.dat.read() == 1, "lost pending 1");
      }
      if (fire(send)) ++pushes;
      if (fire(take)) {
        check(take.dat.read() == pops, "bad FIFO order");
        ++pops;
      }
      if (fire(offer)) {
        check(offer.dat.read() == 0, "only 0 belongs in c_out");
        ++output_pushes;
      }
      if (edge == 7) {
        check(send.vld && send.dat.read() == 3 && offer.vld && offer.dat.read() == 1,
              "both pin offers must survive up to sampled reset");
        check(item(c_in) == in[5] && item(c_out) == 0 &&
              p.holding && p.held.read() == held[5], "state lost before RESET");
#ifdef __SYNTHESIS__
        check(send_returns.read() == 3 && p.push_returns.read() == 1,
              "a blocked call returned before RESET");
#else
        check(send_returns.read() == 4 && p.push_returns.read() == 2,
              "unexpected eager Push return counts");
#endif
      }
      wait(100, SC_PS);
      const int local = p.holding.read() ? p.held.read().to_int() : -1;
      std::cout << "  " << edge << "       " << item(c_in) << "       " << local
                << "       " << item(c_out)
                << (edge == 7 ? "   RESET" : edge > 7 ? "   hold" : "") << "\n";
      check(item(c_in) == in[edge-1] && local == held[edge-1], "wrong input or P state");
      check(item(c_out) == (edge >= 3 && edge <= 6 ? 0 : -1), "wrong output state");
      if (reset) {
        check(!send.vld && !offer.vld && !p.holding && !take.vld && !receive.vld,
              "word or Push survived RESET");
        check(!send_returns.read() && !p.push_returns.read(), "reset control not restored");
      }
      wait();
    }
    check(resets == 1 && pushes == 3 && pops == n_take && output_pushes == 1,
          "lost history, extra reset or spurious transfer");
    std::cout << "History   c_in Push/Pop " << pushes << "/" << pops
              << "   c_out Push/Pop " << output_pushes << "/0   RESET " << resets << "\n";
    checked = true;
  }

  void trace(sc_trace_file *tf) {
    trace_bus(tf, send, "send"); trace_bus(tf, take, "take");
    trace_bus(tf, offer, "offer"); trace_bus(tf, receive, "receive");
    sc_trace(tf, c_in.used, "in_used"); sc_trace(tf, c_out.used, "out_used");
    sc_trace(tf, p.holding, "holding"); sc_trace(tf, p.held, "held");
    sc_trace(tf, send_returns, "send_returns");
    sc_trace(tf, p.push_returns, "p_push_returns");
  }
};

int sc_main(int argc, char **argv) {
  simulation sim(argc, argv);
  Top top("top");
  sim.bind(top);
  sim.start();
  sc_start(7, SC_NS);   // 12.5 ns, between edges 6 and 7
  sim.rst_bar = false;
  sc_start(5, SC_NS);   // sample RESET once, then check two hold edges
  return sim.result(top.checked);
}
