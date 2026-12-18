# 056 · One payload, two completed cycle histories

## Document references · 17 December 2026

* Scheduling rules Appendix S.5, “Claim and scheduling checks,” the Normative Formal Core, B1 “Deterministic Trace Property,” Core.3 and the paragraph “Determinism distinctions.”
* Formal architecture guide §1, “The architecture and its guarantees,” on B1 and Core.QSync, and §2, “Three kinds of order.”

## Run both builds

After sourcing the kit environment, run `./build.sh && ./sim_sc` here.
Repeat with `./build.sh -D__SYNTHESIS__ && ./sim_sc`. Pass a filename
stem to `./sim_sc` to save a VCD. See the [suite notes](../SCHEDULING_EXAMPLES.md).

## What the checker compares

A SystemC controller models the two permitted resolutions of one internal
scheduling choice. The input transfers 42 on edge 1. Both output consumers
continuously request data. The marker process sends 7 on edge 2. After
the input returns, the copying process can issue its output immediately
or wait one additional clock before Issue. A harness callback selects
each branch once. All registered initial values and external stimuli
are identical. The callback has no port and never cancels an offer.

| Completed edge | Early branch | Late branch |
|---|---|---|
| 1 | Empty | Empty |
| 2 | D(42), M(7) | M(7) |
| 3 | Empty | D(42) |
| 4 | Empty | Empty |

Select only the two output transfers. The fixed-root paths have no
combinational feedback. Both runs satisfy the local safety checks on
captured data and the marker. Ignoring cycle numbers gives the same
per-channel histories. Keeping the cycle partition exposes the first
difference at edge 2. Reversing the reporting order of the two independent
events on that edge must leave the early trace unchanged.

The counterexample concerns the modeled choice relation. A B1 claim
about an implementation would require its actual RTL execution semantics.
This simulation shows why settled values and the checked payload property
alone cannot establish that claim.
