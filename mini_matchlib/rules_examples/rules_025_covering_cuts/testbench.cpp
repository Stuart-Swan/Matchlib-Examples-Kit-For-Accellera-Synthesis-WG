#include "dut.h"
#include "history.h"

struct Top : sc_module {
  sc_in<bool> SC_NAMED(clk), SC_NAMED(rst_bar);
  msg_channel<word_t> SC_NAMED(x), SC_NAMED(y), SC_NAMED(rx), SC_NAMED(ry);
  edge_fifo<> SC_NAMED(qx), SC_NAMED(qy);
  dut model;
  history h[6];  // Empty cut and five completed-edge cuts.
  unsigned with_emissions[6] = {};
  bool checked = false;

  SC_HAS_PROCESS(Top);
  Top(sc_module_name name,bool x_first,unsigned value)
      : sc_module(name), model("model",x_first,word_t(value)) {
    model.clk(clk); model.rst_bar(rst_bar); model.x(x); model.y(y);
    qx.clk(clk); qx.rst_bar(rst_bar); qx.put(x); qx.get(rx);
    qy.clk(clk); qy.rst_bar(rst_bar); qy.put(y); qy.get(ry);
#ifndef __SYNTHESIS__
    rx.disable_spawn_in(); ry.disable_spawn_in();
#endif
    rx.rdy = false; ry.rdy = false;   // Keep the committed bytes through the cut.
    SC_THREAD(monitor); sensitive << clk.pos(); reset_signal_is(rst_bar,false);
  }

  void monitor() {
    wait();
    wait();
    int last = -1;
    unsigned emissions = 0;
    for (int t=1; t<=5; ++t) {
      check(fire(x)==(t==model.tx) && fire(y)==(t==model.ty), "unexpected admission time");
      h[t] = h[t-1];
      if (fire(x)) { h[t].mask |= 1; h[t].x = x.dat.read().to_uint(); }
      if (fire(y)) { h[t].mask |= 2; h[t].y = y.dat.read().to_uint(); }
      const int sample = model.z.read().to_int();
      check(sample==(t<=2 ? 5 : 7), "wrong settled value");
      with_emissions[t] = with_emissions[t-1];
      if (sample!=last) {
        with_emissions[t] |= 1u<<emissions++;
        last = sample;
      }
      if (fire(x)) with_emissions[t] |= 4;
      wait(100,SC_PS);
      check(qx.used.read()==(h[t].mask&1) && qy.used.read()==((h[t].mask>>1)&1),
            "history does not reflect FIFO contents");
      if (rx.vld) check(rx.dat.read()==h[t].x, "wrong x record");
      if (ry.vld) check(ry.dat.read()==h[t].y, "wrong y record");
      wait();
    }
    check(emissions==2, "wrong emission count");
    checked = true;
  }

  void trace(sc_trace_file *tf) {
    const std::string p = std::string(name())+".";
    trace_bus(tf,x,p+"x"); trace_bus(tf,y,p+"y");
    sc_trace(tf,model.z,p+"z"); sc_trace(tf,model.reg,p+"reg");
  }
};

int sc_main(int argc,char **argv) {
  simulation sim(argc,argv);
  Top target("target",true,17), source("source",false,17), changed("changed",true,99);
  sim.bind(target); sim.bind(source); sim.bind(changed);
  sim.start();
  sc_start(9,SC_NS);
  check(target.h[5].same(source.h[5]), "missing final match");
  check(!changed.h[5].same(source.h[5]) && !changed.h[5].range_ok(),
        "value corruption escaped comparison");
  unsigned missing = 0;
  for (int t=0; t<=5; ++t) {
    const history& cut = target.h[t];
    bool matched = false;
    for (const auto& s : source.h) matched |= cut.same(s);
    if (!matched) ++missing;
    check(matched==(cut.mask!=1), "wrong exact coverage");
    check(cut.part_of(target.h[5]), "target is not an ideal of the covering cut");
    check(source.h[t].range_ok() && source.h[t].requires_y(), "source property failed");
    check(cut.range_ok() && cut.requires_y()==matched, "wrong target property");
    for (const history *h : {&target.h[t],&source.h[t]})
      check(h->closed([](const history& s){ return s.range_ok(); }), "range closure");
    // x arrives between the two emissions. {u1,u2} is never an observed
    // prefix of this particular target run but is still a required ideal.
    check(target.with_emissions[t]!=3, "unexpected prefix in the second example");
  }
  check(missing==2 && !target.h[5].closed([](const history& s){ return s.requires_y(); }),
        "missing counterexample to closure");
  std::cout << "Final histories match. Two x-only cuts lack an exact source match.\n"
            << "Range check transfers. Requiring y with x fails on {x} (expected).\n";
  order_check(target.with_emissions[5],false); // Deliberately omit succession.
  order_check(target.with_emissions[5],true);
  return sim.result(target.checked && source.checked && changed.checked);
}
