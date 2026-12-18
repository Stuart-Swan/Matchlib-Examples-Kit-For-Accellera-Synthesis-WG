# 073 · When a FIFO transfer is illegal or lost

## Document references · 17 December 2026

* Scheduling rules Appendix N, “Diagnosing a stalled or illegal transfer”, last two rows. See Core.TransferLaw TL2–TL3, Core.12 and E4.
* Formal architecture guide §3, Core.TransferLaw on forced transfers, and §8, “What Lemma B3 proves”, on old-state capacity. Compare [041 · Both requests](../rules_041_fifo_discharge/README.md).

## Run both builds

After sourcing the kit environment, run `./build.sh && ./sim_sc` here.
Repeat with `./build.sh -D__SYNTHESIS__ && ./sim_sc`. Pass a filename
stem to `./sim_sc` to save a VCD. See the [suite notes](../SCHEDULING_EXAMPLES.md).

## Separate two checks on the same edge

All trials claim one entry and the ordinary beginning-of-cycle FIFO law.
A preload, where present, sends 17 on edge 1. The producer offers 42 and
the consumer requests a word on edge 2. The reader uses explicit pins
and the producer uses blocking Push calls in both builds.

| Trial | Target Push | Pop overlap | First diagnosis |
|---|---|---|---|
| empty | 2 | 3 | none |
| full | 3 | 2 | none |
| bypass | 2 | 2 | TL3 on 2, old FIFO empty |
| replace | 2 | 2 | TL3 on 2, old FIFO full |
| veto | none | 2 | TL2 on 2, Pop effect suppressed |

TL2 compares both physical overlaps against updates. TL3 here checks
the old-state capacity conditions on each sampled transfer. The two
illegal simultaneous cases have the same delivered bytes and final
inventory as their respective legal runs. The net occupancy change
cannot diagnose them. Other declared FIFO laws would need their own
tests.

In veto the external reader observes 17 and the queue fails to remove
it. The producer holds 42 through edge 6. This is a deliberate mismatch
between observed handshake and storage effect. The scoreboard records
the edge even when the controller drops its effect. A zero in the
printed timing or diagnosis indicates no such event.
