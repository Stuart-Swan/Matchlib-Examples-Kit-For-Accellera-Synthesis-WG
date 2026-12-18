# 092 · Two Pushes and two roles for a source execution

## Document references · 17 December 2026

* Formal architecture guide §11, “Two independent Pushes”, and §§7–8 on fact correspondence and the workload witness.
* Scheduling rules Appendix K, K.CT.Facts, K.CT.Agreement, K.CT.Witness (KC2–KC4), Core.FinitePrefixAgreement and Core.PolicyS-Sim. See also Appendix G E3 and E4.

## Run both builds

After sourcing the kit environment, run `./build.sh && ./sim_sc` here.
Repeat with `./build.sh -D__SYNTHESIS__ && ./sim_sc`. Pass a filename
stem to `./sim_sc` to save a VCD. See the [suite notes](../SCHEDULING_EXAMPLES.md).

## Separate timing from agreement

One owner pushes 17 and 42 to two initially empty depth-one FIFOs.
Both receivers are waiting. In the workload witness, the second call
waits for the first transfer. A separate eager schedule models the guide's
possible same-edge source match. The calls are independent and issue in
source order within the window. They are separate transactions.

| Trial | Admission edges A, B | Delivery edges A, B | Bytes |
|---|---|---|---|
| witness, explicit serial | 1, 2 | 2, 3 | 17, 42 |
| match, explicit eager | 1, 1 | 2, 2 | 17, 42 |
| library, two ordinary calls, default | 1, 1 | 2, 2 | 17, 42 |
| library, two ordinary calls, Policy S | 1, 2 | 2, 3 | 17, 42 |
| bad, explicit eager control | 1, 1 | 2, 2 | 17, 43 |

The explicit controllers are present in both builds. Only the library
trial lets the port configuration determine its Issue schedule.

## What the monitor checks

The VCD facts mask records admissions A and B as bits 1 and 2 and
deliveries as 4 and 8. At edge 1 the serial mask is 1 and the eager
mask is 3. Each FIFO must satisfy its own ready, transfer and occupancy
laws. Both schedules must deliver all four facts with matching values.

A second comparison looks at the values of the facts already common to
each pair of prefixes. At edge 1 the serial prefix has no B admission
to compare. At edge 2 the wrong byte conflicts on admission, and at
edge 3 on delivery as well. The eager comparator catches the wrong
admission on edge 1. Missing evidence of disagreement on a short prefix
cannot establish completion. This is a finite illustration of the
distinct comparisons, with no all-prefix correspondence claim.
