#include "dut.h"
#include "support.h"

struct Top : sc_module {
  sc_in<bool> SC_NAMED(clk);
  sc_in<bool> SC_NAMED(rst_bar);
  msg_channel<word_t> SC_NAMED(put_a), SC_NAMED(put_b), SC_NAMED(put_c);
  msg_channel<word_t> SC_NAMED(head_a), SC_NAMED(head_b), SC_NAMED(head_c);
  edge_fifo<> SC_NAMED(qa), SC_NAMED(qb), SC_NAMED(qc);
  dut group;
  bool checked = false;

  SC_HAS_PROCESS(Top);
  Top(sc_module_name name, int issue) : sc_module(name), group("group",issue) {
    qa.clk(clk); qa.rst_bar(rst_bar); qa.put(put_a); qa.get(head_a);
    qb.clk(clk); qb.rst_bar(rst_bar); qb.put(put_b); qb.get(head_b);
    qc.clk(clk); qc.rst_bar(rst_bar); qc.put(put_c); qc.get(head_c);
    group.clk(clk); group.rst_bar(rst_bar);
    group.a(head_a); group.b(head_b); group.c(head_c);
    SC_THREAD(producer);
    sensitive << clk.pos();
    reset_signal_is(rst_bar, false);
    SC_THREAD(monitor);
    sensitive << clk.pos();
    reset_signal_is(rst_bar, false);
  }

  void producer() {
    put_a.reset_push(); put_b.reset_push(); put_c.reset_push();
    wait();
    put_a.push(10); put_a.push(11);
    put_b.push(20); put_b.push(21);
    put_c.push(30);
  }

  void monitor() {
    wait();
    wait();
    // Predictions from the serial order or each DIRECT_PORT's own buffer.
    const int a = group.issue>2 ? group.issue : 2;
#ifdef __SYNTHESIS__
    const int b0 = a+2, b = b0+1, c0 = b+2, c = c0+1;
#else
    const int b0 = 2, b = a+1, c0 = 3, c = b+1;
#endif
    const int retire = c+1;
    msg_channel<word_t> *put[] = {&put_a,&put_b,&put_c};
    msg_channel<word_t> *head[] = {&head_a,&head_b,&head_c};
    edge_fifo<> *fifo[] = {&qa,&qb,&qc};
    const int first[] = {1,b0,c0}, second[] = {a+1,b+1,0}, enter[] = {a,b,c};
    unsigned pushes[3] = {}, release[3] = {}, acquired = 0, retired = 0;
    for (int t=1; t<=retire+2; ++t) {
      const bool request = t>=group.issue && t<=retire;
      check(group.pending.read()==request, "batch demand lifetime");
      unsigned accepted = 0, taking = 0, done = 0;
      for (int i=0; i<3; ++i) {
        const unsigned bit = 1u<<i;
        check(fire(*put[i])==(t==first[i] || t==second[i]), "wrong admission time");
        if (fire(*put[i])) {
          check(put[i]->dat.read()==10u*(i+1)+pushes[i], "admitted word mismatch");
          if (pushes[i]) check((acquired & bit) && !retired, "missing extra slack");
          ++pushes[i];
          accepted |= bit;
        }
        check(fire(*head[i])==(t==enter[i]), "wrong acquisition time");
        if (fire(*head[i])) {
          check(head[i]->dat.read()==10u*(i+1) && request, "wrong matching old head");
          taking |= bit;
        }
        check(group.rdy[i].read()==request, "missing group request");
        if (group.vld[i] && group.rdy[i]) {
          check(group.dat[i].read()==10u*(i+1), "wrong terminal word");
          done |= bit;
        }
      }
      // Acquired masks 000, 001 and 011 can only add 001, 010 and 100.
      check(taking==0 || taking==(acquired+1u), "partial group did not advance as a unit");
      for (int i=0; i<3; ++i)
        if (taking & (1u<<i)) release[i] = acquired | taking;
      acquired |= taking;
      check(done==(t==retire ? 7u : 0u), "early, partial or missing retirement");
      if (done) ++retired;
      std::cout << name() << " edge " << t << "   admission mask=" << accepted
                << "   acquire=" << taking << "   retire=" << done << "\n";
      wait(100,SC_PS);
      check(group.at0.read()==(t>=a && t<b) && group.at1.read()==(t>=b && t<c)
            && group.at2.read()==(t==c), "wrong position");
      if (group.at0) check(group.a0.read()==10, "bad first position");
      if (group.at1) check(group.a1.read()==10 && group.b1.read()==20, "bad second position");
      check(group.retired.read()==(retired!=0), "wrong completion state");
      for (int i=0; i<3; ++i) {
        const unsigned staged = group.at2 || (i<=1 && group.at1) || (i==0 && group.at0);
        check(fifo[i]->used.read()+staged==pushes[i]-retired, "member inventory mismatch");
        if (retired) check(group.result[i].read()==10u*(i+1), "wrong captured tuple");
      }
      wait();
    }
    check(retired==1 && release[0]==1 && release[1]==3 && release[2]==7,
          "wrong group membership or retirement count");
    check(head_a.vld && head_a.dat.read()==11 && head_b.vld && head_b.dat.read()==21
          && !head_c.vld, "wrong ingress residue");
#ifdef __SYNTHESIS__
    support::verify(release[0],release[1]);
#endif
    checked = true;
  }

  void trace(sc_trace_file *tf) {
    const std::string p = std::string(name())+".";
    trace_bus(tf,put_a,p+"put_a"); trace_bus(tf,put_b,p+"put_b"); trace_bus(tf,put_c,p+"put_c");
    trace_bus(tf,head_a,p+"head_a"); trace_bus(tf,head_b,p+"head_b");
    trace_bus(tf,head_c,p+"head_c");
    sc_trace(tf,group.pending,p+"pending"); sc_trace(tf,group.retired,p+"retired");
    sc_trace(tf,group.at0,p+"at0"); sc_trace(tf,group.at1,p+"at1"); sc_trace(tf,group.at2,p+"at2");
    for (int i=0; i<3; ++i) {
      const std::string port = p+"out_"+char('a'+i)+".";
      sc_trace(tf,group.vld[i],port+"vld"); sc_trace(tf,group.rdy[i],port+"rdy");
      sc_trace(tf,group.dat[i],port+"dat");
    }
  }
};

int sc_main(int argc, char **argv) {
  simulation sim(argc,argv);
  Top guide("guide",1), delayed("delayed",4);
  sim.bind(guide); sim.bind(delayed);
  sim.start();
  sc_start(16,SC_NS);
  return sim.result(guide.checked && delayed.checked);
}
