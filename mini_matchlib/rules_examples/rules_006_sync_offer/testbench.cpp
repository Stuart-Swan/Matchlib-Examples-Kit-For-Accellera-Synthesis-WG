#include "dut.h"
#include "../rules_common/sim.h"

struct Top : sc_module {
  sc_in<bool> SC_NAMED(clk);
  sc_in<bool> SC_NAMED(rst_bar);
  msg_channel<word_t> SC_NAMED(sent);
  msg_channel<word_t> SC_NAMED(readback);
  sync_channel<> SC_NAMED(sync1);
  edge_fifo<> SC_NAMED(fifo);
  dut owner;
  const int peer_edge;
  bool checked = false, peer_done = false;

  SC_HAS_PROCESS(Top);
  Top(sc_module_name name, bool fill, int peer_start)
      : sc_module(name), owner("owner", fill), peer_edge(peer_start) {
    owner.clk(clk); owner.rst_bar(rst_bar);
    owner.send(sent); owner.barrier(sync1);
    fifo.clk(clk); fifo.rst_bar(rst_bar);
    fifo.put(sent); fifo.get(readback);
#ifndef __SYNTHESIS__
    readback.disable_spawn_in();  // Drive exactly the specified Pop edges.
#endif
    SC_THREAD(reader);
    sensitive << clk.pos();
    reset_signal_is(rst_bar, false);
    SC_THREAD(peer);
    sensitive << clk.pos();
    reset_signal_is(rst_bar, false);
    SC_THREAD(monitor);
    sensitive << clk.pos();
    reset_signal_is(rst_bar, false);
  }

  void reader() {
    readback.rdy = false;
    wait();
    wait();
    readback.rdy = true;  // Ready from edge 2 onward.
  }

  void peer() {
    sync1.reset_push();
    wait();
    wait(peer_edge - 1);
    sync1.sync_write();    // Hold valid until the paired handshake.
    peer_done = true;
  }

  void monitor() {
    wait();
    wait();
    const int push_edge = owner.prefill ? 3 : 2;
    const int sync_edge = peer_edge > push_edge ? peer_edge : push_edge;
    int pushes = 0, syncs = 0, reads = 0;
    for (int t = 1; t <= 7; ++t) {
      const bool push = fire(sent) && sent.dat.read() == 0x22;
      const bool sync = sync1.rdy && sync1.vld;
      const bool filler = owner.prefill && t == 1;
      if (push || sync || fire(readback) || (t >= 2 && t <= sync_edge))
        std::cout << name() << " edge " << t << "   target Push=" << push
                  << "   Pop=" << fire(readback) << "   sync V/R=" << sync1.vld
                  << "/" << sync1.rdy << "   sync commit=" << sync << "\n";
      check(fire(sent) == (filler || t == push_edge), "unexpected FIFO Push");
      check(push == (t == push_edge), "wrong target Push cycle");
      if (t >= 2 && t <= push_edge)
        check(sent.vld && sent.dat.read() == 0x22, "lost target request");
      check(sync1.rdy.read() == (t >= push_edge && t <= sync_edge), "early or lost offer");
      check(sync1.vld.read() == (t >= peer_edge && t <= sync_edge), "peer did not persist");
      check(sync == (t == sync_edge), "wrong synchronization cycle");
      // Complete edge bucket. Count the required predecessor even on a tie.
      if (push) ++pushes;
      if (sync) {
        check(pushes == 1, "interval advanced without its blocking Push");
        ++syncs;
      }
      check(fire(readback) == ((owner.prefill && t == 2) || t == push_edge + 1),
            "wrong FIFO Pop edge");
      if (fire(readback)) {
        ++reads;
        check(readback.dat.read() == (t == 2 ? 0x11 : 0x22), "wrong old head");
      }
      wait(100, SC_PS);
      check(owner.held.read() == (t >= push_edge && t < sync_edge), "wrong held bit");
      check(owner.done.read() == (t >= sync_edge), "wrong done bit");
      wait();
    }
    check(pushes == 1 && syncs == 1 && reads == 1 + owner.prefill, "wrong multiplicity");
    checked = true;
  }

  void trace(sc_trace_file *tf) {
    const std::string p = std::string(name()) + ".";
    trace_bus(tf, sent, p+"send"); trace_bus(tf, readback, p+"readback");
    sc_trace(tf, sync1.vld, p+"valid_sync"); sc_trace(tf, sync1.rdy, p+"ready_sync");
    sc_trace(tf, owner.held, p+"held"); sc_trace(tf, owner.done, p+"done");
    sc_trace(tf, fifo.used, p+"occupancy");
  }
};

int sc_main(int argc, char **argv) {
  simulation sim(argc, argv);
  Top empty("empty", false, 2), full("full", true, 2), late("late", false, 5);
  sim.bind(empty); sim.bind(full); sim.bind(late);
  sim.start();
  sc_start(11, SC_NS);
  return sim.result(empty.checked && full.checked && late.checked &&
                    empty.peer_done && full.peer_done && late.peer_done);
}
