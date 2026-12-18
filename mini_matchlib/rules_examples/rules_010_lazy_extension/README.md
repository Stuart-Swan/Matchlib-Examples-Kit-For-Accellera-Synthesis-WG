# 010 · A compulsory move after acceptance

## Document references · 17 December 2026

* Formal architecture guide §8, “Why allow incidental movement?” and “Simulator guidance,” under “Certificate branches and the theorem hierarchy.”
* Scheduling rules Appendix K, K.CT.LazySerialWitness, K.CT.LazySlack, K.CT.LazySourceExtension (“Protected continuation” and “Scope of the exception”) and K.CT.LazyExtendedStandard.

## Run both builds

After sourcing the kit environment, run `./build.sh && ./sim_sc` here.
Repeat with `./build.sh -D__SYNTHESIS__ && ./sim_sc`. Pass a filename
stem to `./sim_sc` to save a VCD. See the [suite notes](../SCHEDULING_EXAMPLES.md).

## Acceptance and continuation

The guide numbers these edges from zero. A one-entry ingress Q feeds
three one-word locations A, B and C. A hop needs a destination that was
empty at the start of the edge. Q to A is compulsory. The later hops
are optional. The selector chooses A to B on edge 4 and B to C at its
first opportunity. Only the first Pop, D0, is issued.

| Edge | Guide trial | Q, A, B, C after the edge |
|---|---|---|
| 0 | Issue D0 and admit item 0 | 0, –, –, – |
| 1 | Move 0 to A | –, 0, –, – |
| 2 | Admit item 1 before D0 retires | 1, 0, –, – |
| 3 | Send token 99 on the separate output | 1, 0, –, – |
| 4 | Accept token 99 and move 0 to B | 1, –, 0, – |
| 5 | Move 1 to A and 0 to C | –, 1, –, 0 |
| 6 | Retire D0 | –, 1, –, – |

The table shows **word identities**. The console prints **occupancy bits**.
Edge 0 is at 7 ns. The selector is fixed before simulation. The producer
waits for actual input handshakes in both builds. The acceptance token uses
an ordinary blocking Push and Pop through a separate one-entry FIFO.

The entire acceptance edge belongs to the prefix σ. At its end the
monitor records the still-pending D0 as the target. Simulation continues
without a reset or a change of stimulus. The compulsory move of item 1
on edge 5 has no D1 demand. It lies in the protected continuation δ,
so it must be recorded and does not disqualify the earlier lazy prefix.
The monitor stops this check at the end of the edge retiring D0.

## Negative control

The second instance changes one choice. A to B moves on edge 3. This
forces item 1 into A on edge 4, **on the acceptance edge itself**.
The movement is still physically required. The prefix fails the demand
test even though the token was accepted and D0 retires later. The test
passes only if it detects this rejection.

This is an executable check of the movement and cut conditions for a
single target. It provides no general certificate of closure, support
coverage or implementation progress.
