# 020 · Staggered computation from partial caches

## Document references · 17 December 2026

* Scheduling rules Appendix Q, Q.CT.StaggeredInputGroupSpine “Staggered finite matching invariant” and “Staggered finite simultaneous-edge proof.” See Q.CT.InputGroupRepresentation, “Staggered partial joined representation,” “Finite staggered illustration” and “Finite staggered rejection checks.”
* Formal architecture guide §5, “Which word does an internal Pop report?” and “Finite input groups and physical representation,” especially the acquired tuple M_p and the old heads D_p.

## Run both builds

After sourcing the kit environment, run `./build.sh && ./sim_sc` here.
Repeat with `./build.sh -D__SYNTHESIS__ && ./sim_sc`. Pass a filename
stem to `./sim_sc` to save a VCD. See the [suite notes](../SCHEDULING_EXAMPLES.md).

## Build the three positions from empty

Each input FIFO has depth 2. The acquisition positions are 0 for a,
1 for b and 2 for c. Their nominal capacities are 5, 4 and 3. In the
guide trial, each exclusive credit limit is 3. Each position holds
one byte. L selects the low nibble. The first tuple follows these steps.

| Edge | Actual operands and action | Byte after the edge |
|---|---|---:|
| 2 | Acquire a = 0xA3 and store L(a) | 3 |
| 3 | Old K0 + 16 × L(0xB5) | 83 |
| 4 | Old K1 + 32 × L(0xC7), modulo 256 | 51 |
| 5 | Retire the complete group and copy old K2 to U | 51 |

The testbench checks the physical maps on all 16,777,216 byte triples,
including the partial results. Its [ledger](../rules_common/triple_test.h)
checks the old occupants and their channel charges before each edge.
No raw operand is taken from this ledger by the DUT. As in examples 018
and 019, each logical member has its own admission and return identity.

## Reproduce the rules' r = 4 snapshot

Eight groups enter in order. Withholding output ready on edge 12
keeps the fourth result in U through that edge. This allows all three
positions to fill before the next batch. On entry to edge 14, positions
2, 1 and 0 contain groups 4, 5 and 6 respectively. Their old bytes
are 246, 71 and 8. The matching c head is item 5 and b head is item 6.

On 14, group 4 retires, group 5 takes c[5] and group 6 takes b[6].
No new group enters position 0. At the start of 15 the retirement
count is 5, positions 2 and 1 hold groups 5 and 6, and c[6] is at
the head. Inputs a and b have empty ingresses. Their item 7 admissions
on 15 become heads on 16. This distinguishes the predicted ordinal
of a nonempty head from any claim that it must already be present.

| Trial | Exclusive cap | Output stalled on 12 | Retirement edges |
|---|---:|---|---|
| guide | 3 | Yes | 5, 7, 9, 11, 14, 16, 18, 20 |
| same_pause | None | Yes | 5, 7, 9, 11, 14, 16, 18, 20 |
| uncapped | None | No | 5, 7, 9, 11, 13, 15, 17, 19 |

Without the cap and with the same output pause, a[7] is already available
and enters position 0 on edge 14. All three positions are replaced.
The output values and timing still agree with the capped run. The
internal movement checks distinguish those executions.
