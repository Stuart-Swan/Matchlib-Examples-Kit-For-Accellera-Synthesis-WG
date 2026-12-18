# 035 · Reset disposal in a two-stage input path

## Document references · 17 December 2026

* Scheduling rules Appendix J, “Reset disposal and projected properties” following J.LG-ResetBatch-Safe. See J.LocalResetContracts RB0–RB5, RW4–RW5 and the two-location residue in Q.CT.InputStagingResidue.
* Formal architecture guide §5, “What survives an affecting reset,” and §12, the entry on “Reset disposal and projected properties.”

## Run both builds

After sourcing the kit environment, run `./build.sh && ./sim_sc` here.
Repeat with `./build.sh -D__SYNTHESIS__ && ./sim_sc`. Pass a filename
stem to `./sim_sc` to save a VCD. See the [suite notes](../SCHEDULING_EXAMPLES.md).

## Complete the ending edge before counting discarded words

The island includes the producer, a two-entry ingress FIFO, stages a
and b, and the receiver. Identifying payloads make ownership visible.
Before edge 4, b holds 0, a holds 1 and the ingress holds 2. The producer
offers 3 and the consumer is ready. Frozen sources permit one full shift.
The priority is fixed before simulation.

| Trial | Edge 4 handshakes | Words discarded in order from b back to ingress |
|---|---|---|
| reset_only | None | 0, 1, 2 |
| transfer_first | Push(3), Pop(0) | 1, 2, 3 |
| in_hold | None | 0, 1, 2 |
| project | None. Only 0 was admitted. | 0 |

The full shift uses the old a for b and the old ingress head for a.
The DUT exposes disposal taps before clearing validity. An independent
queue updated from the two external handshakes checks every live and
discarded word. After every edge, admissions equal retirements plus
discards plus live inventory. A discard contributes no Pop.

## Hold, release and projection

One RESET occurs on entry on edge 4. The in_hold trial remains in reset
through the observation window. In the other trials edge 5 holds reset,
6 starts the new epoch, 7 admits byte 8 and 10 retires it. A separate
one-entry FIFO outside the footprint delivers 0xa0 on 4 and 0xa1 on 6
in all four trials.

In project the monitor checks the path from the old Push through RESET
and the producer's START to the fresh Push. After hiding the reset and
startup groups, the Push order survives. The observed sequence is now
Push(0), Push(8), Pop(8). The first retirement differs from the first
admission, so the reset-free receive-prefix check must fail.

Both builds use explicit island pins and ordinary library Push calls on
the neighboring FIFO. This extends the movement pattern of
[example 008](../rules_008_frozen_shift/README.md) under a declared reset
protocol. The reset-free staging theorem does not cover this experiment.
