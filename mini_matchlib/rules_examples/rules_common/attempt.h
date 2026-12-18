#pragma once
#include "edge_fifo.h"

// Examples 026 and 027 compare the decision directly at the FIFO pins.
// DIRECT_PORT users of this routine enable explicit access at construction.
inline bool send_word(msg_out<word_t>& out, word_t data, bool blocking) {
#ifdef __SYNTHESIS__
  if (!blocking) return out.push_nb(data);
  out.push(data);
  return true;
#else
  out.dat = data;
  out.vld = true;
  do { sc_core::wait(); } while (blocking && !out.rdy.read());
  out.vld = false;
  return out.rdy.read();
#endif
}
