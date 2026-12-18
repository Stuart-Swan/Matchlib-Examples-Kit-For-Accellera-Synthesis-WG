#pragma once
#include "sim.h"
#include <set>

// Testbench only. Up to four complete groups, named by bits 1,2,4,8.
// vertices is built from commits. Issue alone never inserts a vertex.
struct small_order {
  unsigned vertices = 0;
  unsigned pred[9] = {};

  void commit(unsigned v) {
    check(!(vertices & v), "duplicate group");
    vertices |= v;
  }

  void link(unsigned from, unsigned to) {
    check((vertices & from) && (vertices & to), "missing endpoint");
    pred[to] |= from;
  }

  void close() {
    for (unsigned k=1; k<=8; k*=2)
      for (unsigned v=1; v<=8; v*=2)
        if (pred[v] & k) pred[v] |= pred[k];
    for (unsigned v=1; v<=8; v*=2)
      check(!(pred[v] & v), "cycle in required order");
  }

  // Project *after* closure, retaining paths through hidden groups.
  std::set<unsigned> ideals(unsigned keep) const {
    std::set<unsigned> result;
    keep &= vertices;
    for (unsigned subset=0; subset<16; ++subset) {
      if (subset & ~keep) continue;
      bool closed = true;
      for (unsigned v=1; v<=8; v*=2)
        if ((subset & v) && (pred[v] & keep & ~subset)) closed = false;
      if (closed) result.insert(subset);
    }
    return result;
  }
};
