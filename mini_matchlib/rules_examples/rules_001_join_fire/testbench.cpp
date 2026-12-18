#include "dut.h"
#include <iomanip>
#include <iostream>
#include <string>

class Top : public sc_module {
public:
  dut SC_NAMED(dut1);
  sc_clock clk;
  sc_signal<bool> SC_NAMED(rst_bar);
  msg_channel<word_t> SC_NAMED(in1);
  msg_channel<word_t> SC_NAMED(in2);
  msg_channel<word_t> SC_NAMED(out1);
  msg_channel<word_t> SC_NAMED(out2);
  bool checked = false;

  SC_CTOR(Top) : clk("clk", 1, SC_NS) {
    dut1.clk(clk);
    dut1.rst_bar(rst_bar);
    dut1.in1(in1);
    dut1.in2(in2);
    dut1.out1(out1);
    dut1.out2(out2);

    SC_CTHREAD(reset, clk);
    SC_THREAD(producer1);
    sensitive << clk.posedge_event();
    async_reset_signal_is(rst_bar, false);

    SC_THREAD(producer2);
    sensitive << clk.posedge_event();
    async_reset_signal_is(rst_bar, false);

    SC_THREAD(reader1);
    sensitive << clk.posedge_event();
    async_reset_signal_is(rst_bar, false);

    SC_THREAD(reader2);
    sensitive << clk.posedge_event();
    async_reset_signal_is(rst_bar, false);

    SC_THREAD(monitor);
    sensitive << clk.posedge_event();
    async_reset_signal_is(rst_bar, false);
  }

private:
  sc_signal<bool> SC_NAMED(done1);
  sc_signal<bool> SC_NAMED(done2);

  void reset() {
    rst_bar = false;
    wait(5);
    rst_bar = true;
    wait();
  }

  void producer1() {
    in1.reset_push();
    wait();
    wait();  // Let producer 2 offer 7 alone on edge 0.
    in1.push(3);
    in1.push(4);
  }

  void producer2() {
    in2.reset_push();
    wait();
    in2.push(7);
    in2.push(5);
  }

  void reader1() {
    out1.reset_pop();
    done1 = false;
    wait();
    wait(3);
    if (out1.pop() != 3) SC_REPORT_ERROR("R1", "expected 3");
    if (out1.pop() != 4) SC_REPORT_ERROR("R1", "expected 4");
    done1 = true;
  }

  void reader2() {
    out2.reset_pop();
    done2 = false;
    wait();
    wait(4);  // Request one clock later than reader 1.
    if (out2.pop() != 7) SC_REPORT_ERROR("R2", "expected 7");
    if (out2.pop() != 5) SC_REPORT_ERROR("R2", "expected 5");
    done2 = true;
  }

  // Sample the DUT pins at the positive edge, before sc_signal updates.
  // In the default build a transfer into a skid slot can precede a pop call.
  void monitor() {
    wait();
    wait();
#ifdef __SYNTHESIS__
    const int take7 = 4;
    std::cout << "Policy S (CATAPULT_VIEW)\n";
#else
    const int take7 = 3;
    std::cout << "Throughput accurate (DIRECT_PORT)\n";
#endif
    const int fork2 = take7 + 1;
    const int last = fork2 + 1;
    std::cout << "edge  in1 V/R  in2 V/R   join   fork   out1   out2\n";
    for (int edge = 0; edge <= last + 1; ++edge) {
      const bool j = dut1.d_push_vld && dut1.d_push_rdy;
      const bool j1 = in1.vld && in1.rdy;
      const bool j2 = in2.vld && in2.rdy;
      const bool f = dut1.d_vld && dut1.d_rdy;
      const bool f1 = dut1.e1_push_vld && !out1.vld;
      const bool f2 = dut1.e2_push_vld && !out2.vld;
      const bool x1 = out1.vld && out1.rdy;
      const bool x2 = out2.vld && out2.rdy;
      const unsigned pair = dut1.d_dat.read().to_uint();

      std::cout << std::setw(4) << edge
                << "     " << in1.vld << "/" << in1.rdy
                << "      " << in2.vld << "/" << in2.rdy
                << std::setw(7) << (j ? fields(in1.dat.read(), in2.dat.read()) : "-")
                << std::setw(7) << (f ? fields(pair >> 8, pair & 255) : "-")
                << std::setw(7) << (x1 ? std::to_string(out1.dat.read()) : "-")
                << std::setw(7) << (x2 ? std::to_string(out2.dat.read()) : "-") << "\n";

      if (j != j1 || j != j2 || f != f1 || f != f2)
        SC_REPORT_ERROR("atomicity", "partial join or fork");
      if (edge == 0 && (in1.vld || !in2.vld || !in1.rdy || in2.rdy))
        SC_REPORT_ERROR("idle leg", "only producer 2 should be valid and only leg 1 ready");
      if (j != (edge == 1 || edge == 3) || f != (edge == 2 || edge == fork2))
        SC_REPORT_ERROR("schedule", "unexpected join or fork edge");
      if (edge <= 3 && (!in2.vld || in2.dat.read() != (edge < 2 ? 7 : 5)))
        SC_REPORT_ERROR("P2", "missing or changed offer");
      if (edge >= 1 && edge <= 3 && (!in1.vld || in1.dat.read() != (edge < 2 ? 3 : 4)))
        SC_REPORT_ERROR("P1", "missing or changed offer");
      if (edge > 3 && (in1.vld || in2.vld || in1.rdy || in2.rdy))
        SC_REPORT_ERROR("inputs", "expected idle producers and low readies");
      const bool occupied = edge == 2 || (edge >= 4 && edge <= fork2);
      if (dut1.d_vld != occupied || (occupied && pair != (edge == 2 ? 0x0307u : 0x0405u)))
        SC_REPORT_ERROR("d", "wrong occupancy or packed pair");
      if (edge >= 3 && edge <= take7 && (!out2.vld || out2.dat.read() != 7))
        SC_REPORT_ERROR("e2", "7 must stay valid through its transfer");
      if (x1 != (edge == 3 || edge == last) || x2 != (edge == take7 || edge == last))
        SC_REPORT_ERROR("delivery", "unexpected output transfer edge");
      wait();
    }
    if (!done1 || !done2 || dut1.d_vld || out1.vld || out2.vld)
      SC_REPORT_ERROR("drain", "missing response or occupied slot");
    checked = true;
    sc_stop();
  }

  static std::string fields(unsigned a, unsigned b) {
    return "(" + std::to_string(a) + "," + std::to_string(b) + ")";
  }
};

// An optional filename stem enables the same pin-level traces in both builds.
static void trace_bus(sc_trace_file *tf, msg_channel<word_t>& ch, std::string name) {
  sc_trace(tf, ch.vld, name + ".vld");
  sc_trace(tf, ch.rdy, name + ".rdy");
  sc_trace(tf, ch.dat, name + ".dat");
}

int sc_main(int argc, char **argv) {
  sc_report_handler::set_actions(SC_ERROR, SC_DISPLAY);
  Top top("top");
  sc_trace_file *tf = nullptr;
  if (argc == 2) {
    tf = sc_create_vcd_trace_file(argv[1]);
    sc_trace(tf, top.clk, "clk");
    sc_trace(tf, top.rst_bar, "rst_bar");
    trace_bus(tf, top.in1, "in1");
    trace_bus(tf, top.in2, "in2");
    sc_trace(tf, top.dut1.d_push_vld, "d.push_vld");
    sc_trace(tf, top.dut1.d_push_rdy, "d.push_rdy");
    sc_trace(tf, top.dut1.d_vld, "d.vld");
    sc_trace(tf, top.dut1.d_rdy, "d.rdy");
    sc_trace(tf, top.dut1.d_dat, "d.dat");
    sc_trace(tf, top.dut1.e1_push_vld, "e1.push_vld");
    sc_trace(tf, top.dut1.e2_push_vld, "e2.push_vld");
    trace_bus(tf, top.out1, "out1");
    trace_bus(tf, top.out2, "out2");
  }
  sc_start(40, SC_NS);  // Bound the run even if reset or the monitor stalls.
  if (tf) sc_close_vcd_trace_file(tf);
  if (!top.checked || sc_report_handler::get_count(SC_ERROR)) {
    std::cout << "Simulation FAILED\n";
    return 1;
  }
  std::cout << "Simulation PASSED\n";
  return 0;
}
