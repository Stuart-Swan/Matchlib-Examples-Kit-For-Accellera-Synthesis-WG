# 110 · When has the owner reached the synchronization?

## Document references · 17 December 2026

* Scheduling rules, Core.16 “RTL reach of a synchronization”, Core.16(7), Core.7b, M.7a BF3 and Appendix S.6, “Boundary and synchronization checks”.
* Formal architecture guide §11, “Idle check under BF3”, especially reach before sample 4 and first offer on sample 6. Compare [012](../rules_012_frame_gate/README.md) and [064](../rules_064_protected_access/README.md).

## Run both builds

After sourcing the kit environment, run `./build.sh && ./sim_sc` here.
Repeat with `./build.sh -D__SYNTHESIS__ && ./sim_sc`. Pass a filename
stem to `./sim_sc` to save a VCD. See the [suite notes](../SCHEDULING_EXAMPLES.md).

## Check the marker before relying on it

A serial controller initiates one earlier Push, hidden from the outer
history but visible to the testbench. Once that transfer has occurred,
the controller has no earlier operations left to initiate and moves
directly to the synchronization. The controller spends two cycles there
before offering ready. In this particular controller the path fixes the
reach point. The general rule permits earlier work to be outstanding
where overlap is legal.

The monitor independently reconstructs the pending interval from the
prior transfer and the sync handshake. It checks the candidate mark
against the reach of the earlier operation and the latest legal point.
It then inspects future-only capacity on every pending sample through
commit, including idle samples. A second monitor deliberately trusts
the candidate mark alone.

| Trial | Reach | First offer | Commit | First marker error | First gate error |
|---|---:|---:|---:|---:|---:|
| exact | 4 | 6 | 8 | – | – |
| early | 4 | 6 | 8 | 2 | – |
| late | 4 | 6 | 8 | 4 | – |
| idle | 4 | 6 | 8 | 4 | 4 |
| active | 4 | 6 | 8 | 4 | 4 |
| open | 4 | – | – | 4 | 4 |
| delayed | 6 | 8 | 9 | – | – |
| gate | 4 | 6 | 8 | – | 4 |

The early mark precedes even the hidden operation's reach on edge 3.
The late mark equates reach with the offer. The idle and active faulty
gates expose the future bank on edges 4 and 5 or until it fills. The
active producer transfers 93 on edge 4, compared with edge 9 in the
exact run. The marker-only check misses both faults. The gate trial
separates a bad allocation from a bad mark. The open prefix ends at
edge 11 before any offer. A dash means no such occurrence in that prefix.
Both builds use a paired library sync and explicit future-input pins.
This SystemC controller represents the RTL choices being checked.
