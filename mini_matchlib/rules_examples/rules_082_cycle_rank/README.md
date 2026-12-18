# 082 · Four unit classes on one edge

## Document references · 17 December 2026

* Scheduling rules Appendix J, “Example J.StandardCycleRank”, J.CycleRankOrderWF and J.R2CSuccession. See Core.SyncFenceOrder, E5, RW4 and G.R2CResetLedger.
* Formal architecture guide §2, the discussion of J.CycleRankOrderWF and same-edge completion, and §5, “R2C signals from one settled snapshot”.

## Run both builds

After sourcing the kit environment, run `./build.sh && ./sim_sc` here.
Repeat with `./build.sh -D__SYNTHESIS__ && ./sim_sc`. Pass a filename
stem to `./sim_sc` to save a VCD. See the [suite notes](../SCHEDULING_EXAMPLES.md).

## A concrete instance of the document's rank example

The two explicit endpoints of a rendezvous make one unit M. One owner
also has a prepared paired synchronization A. The peer offers valid on
edge 2. Ready for A requires the blocking Push handshake, which becomes
possible on edge 3. The example uses the same explicit schedule in both
builds. An independent combinational component C reports x + 1.

| Edge | Observed complete units | VCD units mask |
|---|---|---|
| 1 | C1 with value 5 | 1 |
| 2 | none | 0 |
| 3 | M carrying 42, A, C2 carrying 9 and RESET | 30 |
| 4 | reset hold | 0 |
| 5 | C3 carrying the repeated 9 in the new epoch | 32 |

The local restart uses transfer-before-reset priority. The monitor
samples the old pins, counts the three ending units and retains one
RESET. C's comparison state restarts while its ordinal continues.
There is no same-edge sampling dependency between C and the barrier.

The checker builds the graph on six whole units. E5 requires M before A
even though both complete on edge 3. Consecutive C emissions retain their
order. All ending units precede RESET, which precedes C3. Every edge
advances the cycle or, on a tie, the document's class rank. Enumerating
all 64 subsets gives 11 downward-closed sets. In particular M and A may
be kept without C2, and C1 and C2 may be kept without M or A.

Three controls alter only the evidence. Adding C2 before A defeats the
standard rank but a different rank works. Adding A before M creates
a true cycle. Moving C3 to the reset edge fails the standard rank.
No extra ordering is attributed to the DUT by these controls.
