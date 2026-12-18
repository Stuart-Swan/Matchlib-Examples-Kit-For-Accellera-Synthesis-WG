#pragma once
#include "../rules_common/sim.h"

// The six actual completions in the serial example. The only nonempty
// support under study is the matching-admission part of each release.
// Preparation of the single demand is local and input independent.
namespace support {
enum event { A0, A1, B0, B1, C0, G0, count };

inline bool acyclic(unsigned for_a, unsigned for_b) {
  bool edge[count][count] = {};
  // Producer order under the serial discipline.
  edge[A0][A1] = edge[A1][B0] = edge[B0][B1] = edge[B1][C0] = true;
  const event item[] = {A0,B0,C0};
  for (int i=0; i<3; ++i) {
    edge[item[i]][G0] = true;       // Actual group still needs all three.
    if (for_a & (1u<<i)) edge[item[i]][A1] = true;
    if (for_b & (1u<<i)) edge[item[i]][B1] = true;
  }
  for (int k=0; k<count; ++k)
    for (int i=0; i<count; ++i)
      for (int j=0; j<count; ++j)
        edge[i][j] |= edge[i][k] && edge[k][j];
  for (int i=0; i<count; ++i) if (edge[i][i]) return false;
  return true;
}

inline bool covers(unsigned inputs_a, unsigned inputs_b) {
  // Independently derive M_d from the declared acquisition positions.
  const unsigned d[] = {0,1,2};
  const unsigned support[] = {inputs_a,inputs_b};
  for (int target=0; target<2; ++target)
    for (int i=0; i<3; ++i)
      if (d[i]<=d[target] && !(support[target] & (1u<<i))) return false;
  return true;
}

inline void verify(unsigned for_a, unsigned for_b) {
  // Acyclicity alone misses an omitted resource premise. Check the direct
  // release inventories separately, before adding producer order.
  check(covers(for_a,for_b), "wrong per-use admission sets");
  check(acyclic(for_a,for_b), "unexpected cycle with distinct supports");
  check(!acyclic(for_a|for_b,for_b), "merged support did not introduce cycle");
  const unsigned missing_b = for_b & ~2u;
  check(!covers(for_a,missing_b) && acyclic(for_a,missing_b), "missing-b control");
  std::cout << "Serial graph   distinct releases acyclic"
            << "   merged support cyclic   missing b acyclic but incomplete\n";
}
} // namespace support
