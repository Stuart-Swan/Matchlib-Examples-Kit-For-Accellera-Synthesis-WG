# 115 · Which boundary does PushNB match?

## Document references · 17 December 2026

* Scheduling rules, Appendix H §3 on the input skid and rebinding the boundary, Core.NBDecisionSnapshot, Core.10a, E4 and BF1–BF4.
* Formal architecture guide §3, “Which signal decides a poll?”, §8 on serial issue and §11 on capacity and internal movement. This supplemental experiment reuses the [ordinary callers in 100](../rules_100_nb_windows/README.md). Keep that directory alongside this one.

## Run both builds

After sourcing the kit environment, run `./build.sh && ./sim_sc` here.
Repeat with `./build.sh -D__SYNTHESIS__ && ./sim_sc`. Pass a filename
stem to `./sim_sc` to save a VCD. See the [suite notes](../SCHEDULING_EXAMPLES.md).

## Compare API and wire observations separately

The native DUT runs all 256 combinations of four writer and four reader
attempt bits. Each eight-slot window includes two drain polls and two
idle slots. A slot dates the API return. The explicit models receive the
same attempts and bytes. The monitor compares 2,048 slots per build.

* Rendezvous requires both attempts together.
* One and two use actual edge_fifo instances with old-head and old-space
  semantics. A Pop cannot free space for a Push on that same edge.
* Split first moves an old pending output into an empty input skid. A
  reader can then take that word and a writer can refill the pending
  offer. An occupied skid at entry blocks the wire for that slot.

An API mismatch counts a slot once if either status or a returned byte
differs. A wire mismatch counts a different transfer presence or byte.
For the scalar FIFO candidates, the tested wire is the FIFO **ingress**.
For split, it is the **internal** connection between offer and skid. For
the matching models the monitor also checks ready, valid and active data.
An independent record of accepted and transferred bytes checks the split
model's pending data and outcomes in both builds, even when its transfers
differ from the native link.

| Candidate | Write successes | Default API mismatches | Default wire mismatches | Policy S API mismatches | Policy S wire mismatches |
|---|---:|---:|---:|---:|---:|
| Rendezvous | 256 | 848 | 648 | 0 | 0 |
| One | 320 | 324 | 756 | 640 | 256 |
| Two | 472 | 0 | 784 | 848 | 256 |
| Split | 472 | 0 | 0 | 848 | 648 |

In window 0x30, the default API accepts 49 and 50 on edges 385 and 386.
The wire transfers them on 386 and 390. Both API-level storage models
with two locations can account for the successes. Only the split model
also locates the wire transfers correctly. In Policy S neither attempt
succeeds because no reader polls in those two slots.

At the API boundary the split model has the old-empty and old-full
behavior of a two-slot queue. With one outstanding word it can supply
that word and accept a new one, whichever location held the old word.
The observed wire separates the two locations. This experimental match
does not establish two physical RTL FIFO entries, qualify a different
library configuration or imply a universal equivalence.

Waveform mismatch masks use bits 0 through 3 for rendezvous, one, two
and split respectively. The two count signals in the FIFO scopes and
the pending and skid bits provide an independent inventory check.
