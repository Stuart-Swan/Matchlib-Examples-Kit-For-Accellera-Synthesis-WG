#pragma once
#include "../rules_common/triple.h"

// Appendix Q, "Example and rejection scope". Inputs stay separate until
// the atomic terminal. Each first stage masks its old FIFO word.
struct dut : triple {
  stages<1,true> SC_NAMED(sa);
  stages<2,true> SC_NAMED(sb);
  stages<3,true> SC_NAMED(sc);

  dut(sc_module_name name,unsigned n,unsigned cap,unsigned first) : triple(name,cap,false,n,first) {
    sa.clk(clk); sa.rst_bar(rst_bar); sa.head(ha); sa.tail(ta);
    sb.clk(clk); sb.rst_bar(rst_bar); sb.head(hb); sb.tail(tb);
    sc.clk(clk); sc.rst_bar(rst_bar); sc.head(hc); sc.tail(tc);
  }
};
