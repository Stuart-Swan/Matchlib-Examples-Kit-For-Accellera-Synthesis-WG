#include "dut.h"
#include "../rules_common/sim.h"

struct Top : sc_module {
  sc_in<bool> SC_NAMED(clk);
  sc_in<bool> SC_NAMED(rst_bar);
  edge_fifo<> SC_NAMED(q);
  edge_fifo<> SC_NAMED(output_fifo);
  msg_channel<word_t> SC_NAMED(send);
  msg_channel<word_t> SC_NAMED(hop);
  msg_channel<word_t> SC_NAMED(retire);
  msg_channel<word_t> SC_NAMED(token);
  msg_channel<word_t> SC_NAMED(accept);
  sc_signal<bool> SC_NAMED(select_ab);
  sc_signal<bool> SC_NAMED(accepted);
  sc_signal<bool> SC_NAMED(d0_complete);
  dut SC_NAMED(path);
  const int ab_edge;
  bool checked = false;

  SC_HAS_PROCESS(Top);
  Top(sc_module_name name, int choice) : sc_module(name), ab_edge(choice) {
    q.clk(clk); q.rst_bar(rst_bar); q.put(send); q.get(hop);
    path.clk(clk); path.rst_bar(rst_bar); path.ingress(hop); path.terminal(retire);
    path.select_ab(select_ab);
    output_fifo.clk(clk); output_fifo.rst_bar(rst_bar);
    output_fifo.put(token); output_fifo.get(accept);
#ifndef __SYNTHESIS__
    send.disable_spawn_out();
    retire.disable_spawn_in();
#endif
    SC_THREAD(producer);
    sensitive << clk.pos();
    reset_signal_is(rst_bar, false);
    SC_THREAD(consumer);
    sensitive << clk.pos();
    reset_signal_is(rst_bar, false);
    SC_THREAD(selector);
    sensitive << clk.pos();
    reset_signal_is(rst_bar, false);
    SC_THREAD(receiver);
    sensitive << clk.pos();
    reset_signal_is(rst_bar, false);
    SC_THREAD(monitor);
    sensitive << clk.pos();
    reset_signal_is(rst_bar, false);
  }

  void producer() {
    send.vld = false;
    send.dat = 0;
    token.reset_push();
    wait();
    // Enforce serial issue at the physical admissions in both builds.
    for (unsigned i=0; i<2; ++i) {
      send.dat = i;
      send.vld = true;
      do { wait(); } while (!send.rdy.read());
    }
    send.vld = false;
    token.push(99);
  }

  void consumer() {
    retire.rdy = false;
    d0_complete = false;
    wait();
    retire.rdy = true;    // D0 only. No Pop for item 1 is ever issued.
    do { wait(); } while (!retire.vld.read());
    check(retire.dat.read()==0, "wrong singleton retired");
    retire.rdy = false;
    d0_complete = true;
  }

  void selector() {
    select_ab = false;
    wait();
    wait(ab_edge);
    select_ab = true;  // Fixed before the run, independent of acceptance.
    wait();
    select_ab = false;
  }

  void receiver() {
    accept.reset_pop();
    accepted = false;
    wait();
    check(accept.pop()==99, "wrong acceptance token");
    accepted = true;
  }

  void monitor() {
    wait();
    wait();
    bool cut_closed = false, qualified_prefix = true, target_fixed = false;
    int incidental = -1, violations = 0, admissions = 0;
    for (int t=0; t<=6; ++t) {
      const bool take = fire(hop);
      const bool finish = fire(retire);
      const bool accept_now = fire(accept);
      const bool demand = retire.rdy.read();
      const bool outside_demand = take && (hop.dat.read()!=0 || !demand);
      check(fire(send)==(t==0 || t==2), "wrong admission edge");
      if (fire(send)) {
        check(send.dat.read().to_int()==admissions, "admissions out of order");
        ++admissions;
      }
      if (t==2)
        check(path.av && path.a.read()==0 && demand && !d0_complete && !q.used.read(),
              "Push(1) did not use the expected extra slack");
      check(fire(token)==(t==3) && accept_now==(t==4), "wrong acceptance trace");
      check(take == (hop.vld.read() && !path.av.read()), "suppressed compulsory hop");
      check(take == (t==1 || t==ab_edge+1), "wrong first-hop timing");
      check(path.ab.read()==(t==ab_edge) && path.bc.read()==(t==ab_edge+1),
            "wrong optional movement");
      if (path.ab) check(demand && path.a.read()==0, "wrong A to B item");
      if (path.bc) check(demand && path.b.read()==0, "wrong B to C item");
      check(demand && finish==(t==ab_edge+2), "D0 request or retirement mismatch");

      // The complete acceptance edge belongs to the prefix. Classify
      // every movement BEFORE closing it, including any mandatory refill.
      if (outside_demand) {
        ++violations;
        incidental = t;
        if (!cut_closed) qualified_prefix = false;
      }
      if (accept_now) {
        check(!cut_closed && demand && !finish, "bad cut or no pending D0");
        target_fixed = qualified_prefix && admissions==2;
        cut_closed = true;
      }

      wait(100, SC_PS);
      check(accepted.read()==cut_closed, "acceptance call and edge disagree");
      const int inventory = q.used.read()+path.av.read()+path.bv.read()+retire.vld.read();
      check(inventory == admissions-int(d0_complete.read()), "word lost or counted twice");
      if (t==ab_edge+1)
        check(path.av && path.a.read()==1 && !path.bv && retire.vld &&
              retire.dat.read()==0, "simultaneous younger and older moves lost");
      std::cout << name() << " edge " << t << "   held in Q,A,B,C: "
                  << q.used << "," << path.av << "," << path.bv << "," << retire.vld
                  << (t==0 ? "   issue D0, admit 0" : "")
                  << (t==2 ? "   admit 1" : "")
                  << (t==3 ? "   send token" : "")
                  << (accept_now ? "   accept R" : "")
                  << (outside_demand ? "   compulsory move of 1" : "")
                  << (finish ? "   retire D0" : "") << "\n";
      if (finish) {
        check(cut_closed && d0_complete && violations==1, "missing transfer history");
        check(incidental==ab_edge+1, "wrong incidental move");
        check(qualified_prefix==(ab_edge==4) && target_fixed==qualified_prefix,
              "wrong prefix qualification");
        std::cout << name() << (qualified_prefix ? "   movement test passed through R"
                                                : "   REJECT at acceptance (expected)") << "\n";
        checked = true;
        return;           // Stop this check at the last target retirement.
      }
      wait();
    }
  }

  void trace(sc_trace_file *tf) {
    const std::string p = std::string(name()) + ".";
    trace_bus(tf, send, p+"send"); trace_bus(tf, hop, p+"hop");
    trace_bus(tf, retire, p+"retire"); trace_bus(tf, token, p+"token");
    trace_bus(tf, accept, p+"accept");
    sc_trace(tf, path.a, p+"a"); sc_trace(tf, path.b, p+"b");
    sc_trace(tf, path.av, p+"av"); sc_trace(tf, path.bv, p+"bv");
    sc_trace(tf, path.ab, p+"ab"); sc_trace(tf, path.bc, p+"bc");
    sc_trace(tf, accepted, p+"accepted"); sc_trace(tf, d0_complete, p+"d0_complete");
  }
};

int sc_main(int argc, char **argv) {
  simulation sim(argc, argv);
  Top guide("guide",4), early("early",3);
  sim.bind(guide); sim.bind(early);
  sim.start();
  sc_start(8, SC_NS); // 13.5 ns. Guide edge 0 is at 7 ns and edge 6 at 13 ns.
  return sim.result(guide.checked && early.checked);
}
