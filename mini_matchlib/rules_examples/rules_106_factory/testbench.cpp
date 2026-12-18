#include "dut.h"
#include "../rules_common/sim.h"

enum order { seats_first, together, backs_first };

struct Top : sc_module {
  sc_in<bool> SC_NAMED(clk), SC_NAMED(rst_bar);
  msg_channel<word_t> SC_NAMED(seat), SC_NAMED(back);
  sc_signal<unsigned> SC_NAMED(seats), SC_NAMED(backs);
  factory u;
  const order receive;
  bool checked=false;

  SC_HAS_PROCESS(Top);
  Top(sc_module_name name,bool parallel,order how)
    : sc_module(name),u("u",parallel),receive(how) {
    u.clk(clk); u.rst_bar(rst_bar); u.seat(seat); u.back(back);
#ifndef __SYNTHESIS__
    seat.disable_spawn_in(); back.disable_spawn_in();
#endif
    SC_THREAD(receiver); sensitive << clk.pos(); reset_signal_is(rst_bar,false);
    SC_THREAD(monitor); sensitive << clk.pos(); reset_signal_is(rst_bar,false);
  }

  void receiver() {
    seat.rdy=false; back.rdy=false; seats=0; backs=0;
    wait();
    for (unsigned id=1;id<=2;++id) {
      bool s=false, b=false;
      do {
        seat.rdy=!s && (receive!=backs_first || b);
        back.rdy=!b && (receive!=seats_first || s);
        wait();
        if (fire(seat)) {
          check(seat.dat.read()==0x10+id,"seat identity");
          seats=id; s=true;
        }
        if (fire(back)) {
          check(back.dat.read()==0x20+id,"back identity");
          backs=id; b=true;
        }
      } while (!s || !b);
    }
    seat.rdy=false; back.rdy=false;
  }

  void monitor() {
    wait();
    const bool blocked=receive==backs_first;
    const bool fast=receive==together;
    const unsigned gap=fast ? 1 : 2;
    unsigned s=0, b=0;
    for (unsigned minute=1;minute<=7;++minute) {
      // The Pop return is on this edge. A new Push call follows the edge.
      const bool take_s=!blocked && (minute==2 || minute==2+gap);
      const bool take_b=!blocked && (minute==1+gap || minute==1+2*gap);
      check(fire(seat)==take_s && fire(back)==take_b,"timetable transfer");
      s+=take_s; b+=take_b;
      wait(100,SC_PS);
      const unsigned called_s=blocked ? 1 : 1+unsigned(minute>=1+gap);
      const unsigned called_b=blocked ? 0 : u.parallel ? called_s :
                              unsigned(minute>=2)+unsigned(minute>=4);
      check(u.seat_calls.read()==called_s && u.back_calls.read()==called_b,"Push call minute");
      check(seats.read()==s && backs.read()==b,"Pop return minute");
      check(seat.vld.read()==(called_s>s) && back.vld.read()==(called_b>b),"pending offers");
      if (seat.vld.read()) check(seat.dat.read()==0x10+called_s,"seat changed");
      if (back.vld.read()) check(back.dat.read()==0x20+called_b,"back changed");
      check(u.done.read()==(s==2 && b==2),"producer completion");
      if (blocked) check(!seat.rdy.read() && back.rdy.read(),"closed wait");
      wait();
    }
    std::cout << name() << " seat/back returns=" << s << "/" << b;
    if (blocked) std::cout << " closed wait from minute 1\n";
    else std::cout << " last minute=" << 1+2*gap << "\n";
    checked=true;
  }

  void trace(sc_trace_file *tf) {
    const std::string p=std::string(name())+".";
    trace_bus(tf,seat,p+"seat"); trace_bus(tf,back,p+"back");
    sc_trace(tf,u.seat_calls,p+"seat_calls"); sc_trace(tf,u.back_calls,p+"back_calls");
    sc_trace(tf,seats,p+"seats"); sc_trace(tf,backs,p+"backs"); sc_trace(tf,u.done,p+"done");
  }
};

int sc_main(int argc,char **argv) {
  simulation sim(argc,argv);
  Top a("serial",false,seats_first), b("parallel",true,together),
      c("mixed",true,seats_first), d("reverse",false,backs_first);
  sim.bind(a); sim.bind(b); sim.bind(c); sim.bind(d); sim.start(); sc_start(12,SC_NS);
  return sim.result(a.checked && b.checked && c.checked && d.checked);
}
