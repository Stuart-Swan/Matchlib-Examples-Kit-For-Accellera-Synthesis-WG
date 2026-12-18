# 088 · Replay a hidden transfer

## Document references · 17 December 2026

* Scheduling rules Core.ImplIssueOrder, Core.SyncFenceOrder, Appendix G R4, E3–E5 and J.RequiredOrderBasis. The model uses the default cross-interface Issue ordering.
* Formal architecture guide §11, “Seven checks for operational independence”, especially “Replay a hidden transfer”. See also §§2–3 on the order of complete groups and Issue cuts.

## Run both builds

After sourcing the kit environment, run `./build.sh && ./sim_sc` here.
Repeat with `./build.sh -D__SYNTHESIS__ && ./sim_sc`. Pass a filename
stem to `./sim_sc` to save a VCD. See the [suite notes](../SCHEDULING_EXAMPLES.md).

## Execute once and observe twice

One owner has two independent blocking Pushes q1 and q2 on different
rendezvous interfaces. A paired sync s closes their interval and the next
Push follows. Separate peers accept q1 from edge 6 and q2 from edge 5.
A library sync peer offers valid from edge 5. The prepared owner can offer
ready on its final predecessor's transfer edge.

| Schedule | q1 Issue / commit | q2 Issue / commit | s commits | Next Issue |
|---|---|---|---:|---:|
| Default, explicit eager schedule from the guide | 4 / 6 | 4 / 5 | 6 | 7 |
| Policy S, serial control | 4 / 6 | 7 / 7 | 7 | 8 |

The controller explicitly selects the Issue schedule. A default port
by itself supplies no permission to overlap the two calls. In the eager
run q2 completes first. The E3 order of Issues alone creates no strict
order between the two commits.

## What survives hiding?

The checker records physical handshakes and returns, then forms a second
view that omits the whole q1 group. The VCD masks use q1 = 1, q2 = 2,
s = 4, next = 8. Both blocking commits precede s in required order, even
on a tie. There are six full ideals and four projected ideals. The visible
set {q2, s} is legitimate as a projection of {q1, q2, s}. It fails as
a proposed full cut.

Three altered records must fail. They remove q1's Issue when q2 issues,
remove q1's completion at s, or put the next Issue on the very edge of s.
Hiding q1 in the observation changes none of these operational checks.
This is a selected-group projection experiment with one schedule per build.
