# 057 · Two Issues in a single cycle

## Document references · 17 December 2026

* Scheduling rules Appendix R.6, “Open prefixes and issue order,” Appendix S.5, “Partial timestamps” and “Claim and scheduling checks,” Appendix G R4 and E3, and Core.ImplIssueOrder.
* Formal architecture guide §3, “Scheduling and request attribution,” especially “Which cuts count?” See also §2, “Three kinds of order,” on the restriction on scheduling modes.

## Run both builds

After sourcing the kit environment, run `./build.sh && ./sim_sc` here.
Repeat with `./build.sh -D__SYNTHESIS__ && ./sim_sc`. Pass a filename
stem to `./sim_sc` to save a VCD. See the [suite notes](../SCHEDULING_EXAMPLES.md).

## Watch the intermediate Issue set

One process reaches independent input calls A then B. Both use one-edge
attempts, with the guide's decision edge 4. The two ready outputs are
the process-owned requests. The controller uses explicit mini_matchlib
pins in both builds. Separate Issue steps use a zero-time wait between
signal updates. The batch assigns both pins in one update.

For this model the monitor records a cut at each nonempty update of
the request set. That interpretation is local to the explicit controller.
A printed ordering of assignments cannot split a single update. The
VCD summary signals preserve the first mask and number of cuts even
when a viewer combines deltas with the same physical timestamp.

| Trial | Issue masks in order | Successful calls | Prefix check |
|---|---|---|---|
| ordered | 1, 3 | A and B | Accept |
| reversed | 2, 3 | A and B | Reject at mask 2 |
| batch | 3 | A and B | Accept |
| miss | 1, 3 | B only | Accept |
| miss_reversed | 2, 3 | B only | Reject at mask 2 |

Masks 1 and 2 mean A alone and B alone. Mask 3 means both. The first
cut containing B must already include A. The final set and the two
cycle numbers cannot expose a reversed intermediate step. A failed
A has an Issue even though it never transfers.

The final check considers two finite menus of permitted schedules.
Both contain the successful ordered run. The second menu also permits
the reversal and fails the mode restriction. The indivisible case is
an implementation schedule. The source comparison uses distinct L1
steps. Neither compiler flag generates a new schedule for this test.
