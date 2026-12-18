# 026 · Successful poll before a wait

## Document references · 17 December 2026

* Scheduling rules Appendix R.6, “Successful poll before a wait.” See Core.SyncFenceOrder, R3/E5 and J.RequiredOrderBasis.
* Formal architecture guide §2, “Three kinds of order,” especially the table “Message calls around a synchronization.”

## Run both builds

After sourcing the kit environment, run `./build.sh && ./sim_sc` here.
Repeat with `./build.sh -D__SYNTHESIS__ && ./sim_sc`. Pass a filename
stem to `./sim_sc` to save a VCD. See the [suite notes](../SCHEDULING_EXAMPLES.md).

## What the four instances retain

Observe only the target FIFO admission P and the immediately following
unary release S. The FIFO has one slot. Issue is the first edge with
the target request active. A successful decision must agree with the
ready/valid transfer on that edge. Edge 4 drains the FIFO for a byte
check. The setup and drain are outside the retained groups.

| Trial | Target at edge 2 | S edge | Whole-group ideals |
|---|---|---|---|
| poll_ok | PushNB succeeds | 3 | ∅, P, S, PS |
| poll_miss | PushNB fails after a filler on edge 1 | 3 | ∅, S |
| block | Blocking Push completes | 3 | ∅, P, PS |
| tie | Blocking Push completes with prepared S | 2 | ∅, P, PS |

The first three owners perform an ordinary `wait()` after the call.
The tie uses a separate scheduled controller with an already prepared
unary wait and a release gated by the last blocking commit. It has no
sync peer. The tie illustrates a permitted schedule, without asking a
sequential C++ call followed by another wait to consume zero clocks.

The monitor records commits first. It then applies E5 and enumerates
the down-closed subsets with [small_order.h](../rules_common/small_order.h).
S alone is a legal ideal in the successful poll case even though the
simulation never reaches an execution prefix containing only S.

[attempt.h](../rules_common/attempt.h) uses the serial library calls
in Policy S and drives the same FIFO pins explicitly in DIRECT_PORT.
This fixes the attempt boundary in both builds. A failed attempt leaves
the filler intact and contributes no P vertex.
