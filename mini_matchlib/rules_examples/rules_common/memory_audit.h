#pragma once
#include "split_memory.h"

// Core.MemSyncOrder, one dynamic key and one declared path. The low write
// is the logical store commit and the first of its two required effects.
// A completed access log alone cannot tell us that the high part is due.
struct fence_audit {
  enum verdict { ok, missing, early_read, crossed, late_write };
  const unsigned required;
  unsigned stored=0, loaded=0;
  int sync_time=0, first_bad=0;
  bool canceled=false;
  verdict reason=ok;

  explicit fence_audit(bool prior_store) : required(prior_store ? 3u : 0u) {}

  void reject(verdict why, int t) {
    if (reason==ok) { reason=why; first_bad=t; }
  }
  void complete(int t) {
    check(!sync_time && !canceled, "reused sync key");
    sync_time=t;
  }
  void cancel() {
    check(!sync_time && !canceled, "canceled a completed or retired key");
    canceled=true;
  }

  void effect(unsigned op, int t) {
    switch (op) {
    case idle: case mirror_hi: return;
    case merge_hi: reject(crossed,t); return;
    case write_lo: case write_hi:
      if (sync_time && t>sync_time) reject(late_write,t);
      stored |= op==write_lo ? 1u : 2u;
      return;
    case read_lo: case read_hi:
      if (!sync_time || t<=sync_time) reject(early_read,t);
      loaded |= op==read_lo ? 1u : 2u;
      return;
    default: check(false, "unmapped commit");
    }
  }
  void close_cycle(int t) {
    if (sync_time==t && (stored & required)!=required) reject(missing,t);
  }
};
