#include "dut.h"
#include "../rules_common/sim.h"
#include <array>

struct outcome {
  bool write, read;
  unsigned value;
  bool operator==(const outcome& y) const {
    return write==y.write && read==y.read && (!read || value==y.value);
  }
};

struct Top : sc_module {
  sc_in<bool> SC_NAMED(clk), SC_NAMED(rst_bar);
  msg_channel<word_t> SC_NAMED(link);
  sc_vector<msg_channel<word_t>> put{"put",3}, get{"get",3};
  dut native{"native"};
  edge_fifo<1> one{"one"};
  edge_fifo<2> two{"two"};
  split_model split{"split"};
  sc_signal<unsigned> SC_NAMED(api_diff), SC_NAMED(wire_diff);
  bool checked=false;

  SC_CTOR(Top) {
    native.clk(clk); native.rst_bar(rst_bar); native.tx(link); native.rx(link);
    one.clk(clk); one.rst_bar(rst_bar); one.put(put[0]); one.get(get[0]);
    two.clk(clk); two.rst_bar(rst_bar); two.put(put[1]); two.get(get[1]);
    split.clk(clk); split.rst_bar(rst_bar); split.put(put[2]); split.get(get[2]);
#ifndef __SYNTHESIS__
    for (unsigned j=0;j<3;++j) { put[j].disable_spawn_out(); get[j].disable_spawn_in(); }
#endif
    SC_THREAD(compare); sensitive << clk.pos(); reset_signal_is(rst_bar,false);
  }

  void drive(bool w,bool r,unsigned v) {
    for (unsigned j=0;j<3;++j) { put[j].vld=w; put[j].dat=v; get[j].rdy=r; }
  }

  void compare() {
    drive(false,false,0); api_diff=0; wire_diff=0;
    wait();
    using counts=std::array<unsigned,4>;
    counts writes{}, mismatches{}, windows{}, transfers{};
    int waiting=-1, retained=-1;
    for (unsigned k=0;k<256;++k) {
      unsigned seen=0;
      for (unsigned t=0;t<8;++t) {
        const unsigned v=(17*k+t+1)%256;
        const bool w=t<4 && ((k>>4)&(1u<<t));
        const bool r=(t<4 && (k&(1u<<t))) || t==4 || t==5;
        drive(w,r,v);
        wait();
        // B=0 is a direct rendezvous. B=1 and B=2 are the two physical
        // edge_fifo instances. The fourth model declares its own internal wire.
        outcome model[4]={{w && r,w && r,v},{},{},{}};
        for (unsigned j=0;j<3;++j)
          model[j+1]={fire(put[j]),fire(get[j]),get[j].dat.read().to_uint()};
        check(model[2]==model[3],"two-location API disagreement");
        // The split candidate must be correct even in the build where
        // its wire is expected to differ from the native one.
        check(split.wire.vld.read()==(waiting>=0) && split.wire.rdy.read()==(retained<0),
              "split inventory and readiness");
        if (waiting>=0) check(split.wire.dat.read().to_int()==waiting,"split pending byte");
        if (fire(split.wire)) { retained=waiting; waiting=-1; }
        const outcome expected={w && waiting<0,r && retained>=0,unsigned(retained)};
        check(model[3]==expected,"split reference outcomes");
        if (expected.read) retained=-1;
        if (expected.write) waiting=int(v);
        const bool wire=fire(link);
        unsigned wire_mask=0;
        for (unsigned j=0;j<4;++j) {
          writes[j]+=model[j].write;
          const bool fire_j=j==3 ? fire(split.wire) : model[j].write;
          const unsigned data_j=j==3 ? split.wire.dat.read().to_uint() : v;
          if (wire!=fire_j || (wire && data_j!=link.dat.read())) {
            ++transfers[j]; wire_mask|=1u<<j;
          }
        }
#ifdef __SYNTHESIS__
        check(link.vld.read()==w && link.rdy.read()==r,"rendezvous pins");
#else
        check(link.vld.read()==split.wire.vld.read() && link.rdy.read()==split.wire.rdy.read(),
              "split wire offers");
        if (link.vld.read()) check(link.dat.read()==split.wire.dat.read(),"pending data");
#endif
        wait(100,SC_PS);
        const unsigned ws=native.write_status.read(), rs=native.read_status.read();
        check((ws!=0)==w && (rs!=0)==r && ws<3 && rs<3,"attempt mask");
        const outcome actual={ws==2,rs==2,native.delivered.read().to_uint()};
        unsigned api_mask=0;
        for (unsigned j=0;j<4;++j) {
          if (!(model[j]==actual)) { ++mismatches[j]; api_mask|=1u<<j; }
        }
        api_diff=api_mask; wire_diff=wire_mask; seen|=api_mask;
#ifdef __SYNTHESIS__
        check(!(api_mask&1) && !(wire_mask&1),"serial rendezvous mismatch");
#else
        check(!(api_mask&12) && !(wire_mask&8),"default split mismatch");
#endif
        check(two.used.read()==unsigned(split.pending.read())+unsigned(split.skid.read()),
              "logical backlog");
        if (t>=5) check(!one.used.read() && !two.used.read() && waiting<0 && retained<0,"reference drain");
      }
      for (unsigned j=0;j<4;++j) windows[j]+=(seen>>j)&1;
    }
    drive(false,false,0);
    check(writes==counts{{256,320,472,472}},"reference write counts");
#ifdef __SYNTHESIS__
    check(mismatches==counts{{0,640,848,848}} && windows==counts{{0,240,240,240}},"serial API");
    check(transfers==counts{{0,256,256,648}},"serial transfer comparison");
#else
    check(mismatches==counts{{848,324,0,0}} && windows==counts{{240,148,0,0}},"default API");
    check(transfers==counts{{648,756,784,0}},"default transfer comparison");
#endif
    const char *label[]={"rendezvous","one","two","split"};
    for (unsigned j=0;j<4;++j)
      std::cout << label[j] << " writes=" << writes[j] << " API mismatches=" << mismatches[j]
                << " affected windows=" << windows[j] << " transfer mismatches=" << transfers[j] << "\n";
    checked=true;
  }

  void trace(sc_trace_file *tf) {
    trace_bus(tf,link,"link"); trace_bus(tf,split.wire,"split.wire");
    const char *label[]={"one.","two.","split."};
    for (unsigned j=0;j<3;++j) {
      const std::string p=label[j];
      trace_bus(tf,put[j],p+"put"); trace_bus(tf,get[j],p+"get");
    }
    sc_trace(tf,one.used,"one.used"); sc_trace(tf,two.used,"two.used");
    sc_trace(tf,split.pending,"split.pending"); sc_trace(tf,split.skid,"split.skid");
    sc_trace(tf,native.write_status,"writes"); sc_trace(tf,native.read_status,"reads");
    sc_trace(tf,native.delivered,"delivered"); sc_trace(tf,api_diff,"api_diff");
    sc_trace(tf,wire_diff,"wire_diff");
  }
};

int sc_main(int argc,char **argv) {
  simulation sim(argc,argv);
  Top top("top"); sim.bind(top); sim.start(); sc_start(2058,SC_NS);
  return sim.result(top.checked);
}
