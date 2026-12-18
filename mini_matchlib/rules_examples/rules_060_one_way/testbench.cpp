#include "dut.h"
#include "../rules_common/sim.h"
#include <vector>

struct Top : sc_module {
  sc_in<bool> SC_NAMED(clk), SC_NAMED(rst_bar);
  sc_signal<bool> SC_NAMED(valid), SC_NAMED(ready);
  sc_signal<word_t> SC_NAMED(in_data), SC_NAMED(out_data);
  msg_channel<word_t> SC_NAMED(input_ref), SC_NAMED(output_ref);
  sc_signal<unsigned> SC_NAMED(bad_in), SC_NAMED(bad_out);
  dut u;
  bool checked = false;

  SC_HAS_PROCESS(Top);
  Top(sc_module_name name,bool busy,bool empty) : sc_module(name),u("u",busy,empty) {
    u.clk(clk); u.rst_bar(rst_bar); u.vld(valid); u.rdy(ready);
    u.in_data(in_data); u.out_data(out_data);
#ifndef __SYNTHESIS__
    input_ref.disable_spawn_out(); input_ref.disable_spawn_in();
    output_ref.disable_spawn_out(); output_ref.disable_spawn_in();
#endif
    SC_METHOD(reference); sensitive << valid << ready << in_data << out_data << rst_bar;
    SC_THREAD(drive); sensitive << clk.pos(); reset_signal_is(rst_bar,false);
    SC_THREAD(monitor); sensitive << clk.pos(); reset_signal_is(rst_bar,false);
  }

  void reference() {
    input_ref.vld = valid.read(); input_ref.rdy = rst_bar.read();
    input_ref.dat = in_data.read();
    output_ref.vld = rst_bar.read(); output_ref.rdy = ready.read();
    output_ref.dat = out_data.read();
  }

  void drive() {
    valid = false; ready = false; in_data = 0;
    wait();
    for (unsigned e=1; e<=7; ++e) {
      valid = e==1 || e==2 || e==4 || e==6;
      ready = e==1 || e==2 || e==4 || e==6;
      in_data = e<=2 ? 9 : e<=4 ? 15 : e<=6 ? 21 : 25;
      wait();
    }
  }

  void monitor() {
    wait(); wait();
    unsigned failure_in = 0, failure_out = 0;
    std::vector<unsigned> in_ref, out_ref, actual_in, actual_out;
    for (unsigned e=1; e<=7; ++e) {
      const bool a = fire(input_ref), b = fire(output_ref);
      const unsigned x = input_ref.dat.read().to_uint(), y = output_ref.dat.read().to_uint();
      check(a==valid.read() && b==ready.read(), "missing complement not tied high");
      if (a) in_ref.push_back(x);
      if (b) out_ref.push_back(y);
      wait(100,SC_PS);
      if (a!=u.accepted.read() && !failure_in) failure_in = e;
      if (b!=u.supplied.read() && !failure_out) failure_out = e;
      if (u.accepted.read()) actual_in.push_back(x);
      if (u.supplied.read()) actual_out.push_back(y);
      bad_in = failure_in; bad_out = failure_out;
      check(u.count.read()==actual_out.size(), "producer accounting");
      wait();
    }
    const std::vector<unsigned> all{9,9,15,21}, missing{9,15,21};
    check(in_ref==all && out_ref==all, "repeated or missing reference word");
    check(actual_in==(u.miss_input ? missing : all) && u.sum.read()==(u.miss_input ? 45u : 54u),
          "receiver effect");
    check(actual_out==(u.miss_output ? missing : all), "producer effect");
    check(failure_in==(u.miss_input ? 2u : 0u) && failure_out==(u.miss_output ? 2u : 0u),
          "one-way refinement verdict");
    std::cout << name() << "   reference=4   accepted=" << actual_in.size()
              << " supplied=" << actual_out.size() << "   first mismatch="
              << failure_in << "/" << failure_out << "\n";
    checked = true;
  }

  void trace(sc_trace_file *tf) {
    const std::string p = std::string(name())+".";
    trace_bus(tf,input_ref,p+"input"); trace_bus(tf,output_ref,p+"output");
    sc_trace(tf,valid,p+"valid"); sc_trace(tf,ready,p+"ready");
    sc_trace(tf,in_data,p+"in_data"); sc_trace(tf,out_data,p+"out_data");
    sc_trace(tf,u.accepted,p+"accepted"); sc_trace(tf,u.supplied,p+"supplied");
    sc_trace(tf,u.sum,p+"sum"); sc_trace(tf,u.count,p+"count");
    sc_trace(tf,bad_in,p+"bad_in"); sc_trace(tf,bad_out,p+"bad_out");
  }
};

int sc_main(int argc,char **argv) {
  simulation sim(argc,argv);
  Top a("good",false,false), b("busy",true,false), c("empty",false,true);
  sim.bind(a); sim.bind(b); sim.bind(c);
  sim.start(); sc_start(12,SC_NS);
  return sim.result(a.checked && b.checked && c.checked);
}
