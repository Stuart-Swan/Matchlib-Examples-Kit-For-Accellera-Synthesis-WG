#pragma once
#include "../rules_common/sim.h"

// One occurrence per endpoint in one epoch. The keys x and y are
// independent. Each record consists of its key and transferred byte.
struct history {
  unsigned mask = 0, x = 0, y = 0;

  bool part_of(const history& larger) const {
    return (mask & ~larger.mask)==0 &&
           (!(mask&1) || x==larger.x) && (!(mask&2) || y==larger.y);
  }

  bool same(const history& other) const { return mask==other.mask && part_of(other); }
  bool range_ok() const { return (!(mask&1) || x<32) && (!(mask&2) || y<32); }
  bool requires_y() const { return !(mask&1) || (mask&2); }

  bool closed(bool (*property)(const history&)) const {
    if (!property(*this)) return true;
    // No order between x and y. Every whole-record subset is an ideal.
    for (unsigned s=0; s<4; ++s) {
      if ((s & ~mask)!=0) continue;
      history part = *this;
      part.mask = s;
      if (!property(part)) return false;
    }
    return true;
  }
};

// Second binding, guide section 6. Bits 1, 2 and 4 represent u1, u2
// and x. Restrict the property to the same induced order used for ideals.
inline void order_check(unsigned observed,bool succession) {
  unsigned count = 0, failures = 0, bad = 0;
  for (unsigned s=0; s<=observed; ++s) {
    if (s & ~observed) continue;
    if (succession && (s&2) && !(s&1)) continue;
    ++count;
    const bool ordered = succession && (s&3)==3;
    if (ordered && !(s&4)) { ++failures; bad = s; }
  }
  std::cout << "Succession=" << succession << "   ideals=" << count
            << "   violations=" << failures << "\n";
  check(observed==7 && count==(succession ? 6u : 8u), "wrong ideal set");
  check(failures==unsigned(succession) && (!succession || bad==3), "wrong violating ideal");
}
