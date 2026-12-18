# 078 · Can the same history cover the tail?

## Document references · 17 December 2026

* Scheduling rules Appendix J, J.CoveringCutSafety, “History-preserving tail” and the reset-only SilentCycle counterexample. See Core.CycleResult, RW2 and Appendix J, MoveAB.
* Formal architecture guide §2, “Three questions have different answers”, and §6, “History-preserving tail”. Compare [002 · MoveAB](../rules_002_move_ab/README.md).

## Run both builds

After sourcing the kit environment, run `./build.sh && ./sim_sc` here.
Repeat with `./build.sh -D__SYNTHESIS__ && ./sim_sc`. Pass a filename
stem to `./sim_sc` to save a VCD. See the [suite notes](../SCHEDULING_EXAMPLES.md).

## Three questions at each edge

Which pins transferred, which message labels are in Σ, and which groups
survive in the outer history? The full message selection includes both
legs of a single indivisible internal movement. An alternative selection
hides the movement. Both outer projections erase it. Both retain RESET
as a separate group outside the message alphabet. No R2C component is
present in this example.

A Push of 33 enters A on edge 2. Save the outer history there. On edge 3
one ready/valid/data handshake moves 33 to B. The full selection sees
a nonsilent cycle. The alternate selection sees a silent cycle. Neither
adds an outer group. Occupancy has moved in both views.

| Trial | First later change | Outer records through 10 |
|---|---|---|
| held | none | Push 33 |
| reset | 6 | Push 33, RESET |
| late | 8 | Push 33, Pop 33 |

The reset-only edge clears the sender, queues and sink together. It
has no selected message event, yet adds RESET. Subsequent reset hold
adds no second occurrence. Late delivery follows a quiet interval.
A history unchanged at one cut gives no guarantee beyond that cut.

These explicit pins have no automatic prefetch in either build. The
checker tracks both queues, the retained byte, reset entry and the
ordered records. Its finite result covers only the illustrated tails.
