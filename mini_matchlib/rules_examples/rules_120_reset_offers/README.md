# 120 · Reset with two unread PushNB successes

## Document references · 17 December 2026

* Scheduling rules, Appendix H §3, Core.NBDecision, Core.RegisteredResetBatch, RW2–RW4 and the BF1–BF2 inventory requirements.
* Formal architecture guide §§5 and 11 on reset disposal and storage completeness. Compare [085](../rules_085_skid_restart/README.md) and the [split model in 115](../rules_115_pushnb_models/README.md).

## Run both builds

After sourcing the kit environment, run `./build.sh && ./sim_sc` here.
Repeat with `./build.sh -D__SYNTHESIS__ && ./sim_sc`. Pass a filename
stem to `./sim_sc` to save a VCD. See the [suite notes](../SCHEDULING_EXAMPLES.md).

## Count both sides of the wire

The ordinary library writer can attempt 49 on edge 1 and 50 on edge 2.
The old reader is idle except in polled, where it attempts one read on
edge 2. A single reset covers both endpoints. Edge 4 resets, 5 holds
and 6 restarts. All trials poll on edges 7 through 12 and offer one
fresh word on edge 9. The monitor alone keeps the history across reset.

| Trial | Old attempts | Default pending output at reset | Default input skid at reset | Fresh byte |
|---|---|---:|---:|---:|
| empty | none | 0 | 0 | 99 |
| one | 49 | 0 | 1 | 99 |
| two | 49, 50 | 1 | 1 | 99 |
| polled | 49, 50 | 0 | 1 | 99 |
| repeat | 49, 50 | 1 | 1 | 49 |

In the default two-word run, 49 crosses on edge 2. The offer of 50
remains stalled on edge 3. A monitor counting only crossed words would
overlook one successful API write that still needs disposition. The
checker infers each location using API successes and wire handshakes.
It charges the difference between writes and handshakes to the pending
offer, and the difference between handshakes and reads to the skid.

Policy S has zero old inventory in every row. The only successful old
rendezvous is in polled. It returns **50**, whereas the default poll
returns **49** and 50 crosses on edge 3. Each call gets one opportunity.
A miss is never retried as the same occurrence.

After reset there must be exactly one successful read, on edge 10 by
default and edge 9 in Policy S. The early probes must miss even when
the fresh value repeats an old byte. This is an observed library reset
experiment. The two API locations do not establish an RTL FIFO depth.
