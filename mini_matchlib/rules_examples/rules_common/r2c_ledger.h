#pragma once
#include "sim.h"

// Testbench only. G.R2CResetLedger for one fixed nonempty slice.
// Pack a multibit vector into one unsigned value for comparison.
struct r2c_ledger {
  bool seen = false;
  unsigned last = 0, k = 0, epoch = 0;

  void restart(unsigned key) {
    epoch = key;
    seen = false;
    last = 0;             // Ignored until seen. Keep the global ordinal.
  }
};

// ERB2. Construct at SettlePoint. Visit actual source steps in order.
// A selected F fact alone cannot set independent. The caller supplies
// participation and any already determined request for a fresh record.
struct r2c_cycle {
  r2c_ledger& history;
  const unsigned frozen;
  const bool participates;
  bool placed = false;

  r2c_cycle(r2c_ledger& h, unsigned v, bool active = true)
      : history(h), frozen(v), participates(active) {}

  bool step(bool independent, bool closing = false, bool fresh = false) {
    if (placed || !(independent || closing)) return false;
    placed = true;
    if (!participates) return false;
    if (history.seen && history.last == frozen && !fresh) return false;
    history.seen = true;
    history.last = frozen;
    ++history.k;
    return true;
  }
};
