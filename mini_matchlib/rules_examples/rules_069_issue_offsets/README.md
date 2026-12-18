# 069 · Equal Issue cycles at an iteration boundary

## Document references · 17 December 2026

* Scheduling rules, E3 including “Strict scalar case”, Core.IC(4), Core.ImplIssueOrder and Appendix B, B.CT.EndpointOrder.
* Formal architecture guide §9, “Where placement and service can fail”, especially “When equal issue cycles matter”.

## Run both builds

After sourcing the kit environment, run `./build.sh && ./sim_sc` here.
Repeat with `./build.sh -D__SYNTHESIS__ && ./sim_sc`. Pass a filename
stem to `./sim_sc` to save a VCD. See the [suite notes](../SCHEDULING_EXAMPLES.md).

## Two iterations at offsets 0 and 2

The source order is 10, 11, 20, 21. Each token denotes a distinct
blocking Push in one reset epoch. The first token of each iteration
goes to A. The last goes to B in the split runs and A in the scalar
runs. Every receiver is ready. A single SystemC signal update per
launch window defines the indivisible cut. There are no intermediate
Issue cuts within it. The test checks each resulting prefix.

| Endpoints | II | Proposed Issues | Observed transfers | First failure |
|---|---|---|---|---|
| A, B | 2 | 1, 3, 3, 5 | 4 | none |
| A only | 2 | 1, 3, 3, 5 | 3 | edge 3 |
| A, B | 3 | 1, 3, 4, 6 | 4 | none |
| A only | 3 | 1, 3, 4, 6 | 4 | none |

The offset difference 2 may equal II for the two distinct endpoints.
Core.IC(4) requires strict separation for the scalar case here. In
the failed proposal 11 and 20 claim A together. Only 11 reaches the
pins. The erroneous controller drops 20 and advances, so the physical
prefix has a hole when 21 appears on edge 5. The checker requires
both diagnoses. It never counts the losing claim as an Issue.

Bits 0 through 3 of `claims` represent the proposed owners in source
order. Compare them before each edge with `transferred` just after it.
The explicit schedule is identical in both port builds. This experiment
assumes the declared fixed offsets and no stalls.
