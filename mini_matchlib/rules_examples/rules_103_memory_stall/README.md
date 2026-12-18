# 103 · A memory stall with independent progress

## Document references · 17 December 2026

* Scheduling rules, Core.MemProfile MP1, MP2 and the finite-history safety case of MP5. Contrast MP5's K.CT completion case.
* Formal architecture guide §5, the MP5 example of another process committing a selected output during a memory stall.

## Run both builds

After sourcing the kit environment, run `./build.sh && ./sim_sc` here.
Repeat with `./build.sh -D__SYNTHESIS__ && ./sim_sc`. Pass a filename
stem to `./sim_sc` to save a VCD. See the [suite notes](../SCHEDULING_EXAMPLES.md).

## Compare the whole prefix at every edge

Each trial runs two SystemC systems. One uses a logical read of X[3] = 67.
The other moves that value into a private register on edge 3. The selected
history records request, reply, independent output and client result in
edge buckets. An empty bucket is meaningful under this fixed timing
contract. The monitor also checks the source against a hand-derived trace.
It retains the first mismatch across all subsequent cuts.

The request commits on edge 1. A separate producer transfers 1, 2, 3, 4, 5
on edges 2, 4, 6, 8, 10. Both sinks are always ready. Compare the 11
successive prefixes through edge 11 in both builds.

| Trial | Reply | Client result | First unequal prefix |
|---|---|---|---|
| stalled | none | none | none |
| resumed | 67 on edge 7 | 68 on edge 8 | none |
| damaged | none | none | edge 4, side output 238 instead of 2 |

The damaged trace agrees again on each later individual bucket. Its
history remains unequal. Checking only the memory interface misses this
error. The no-service branch explicitly waits forever. A finite run
checks only the listed prefixes. It cannot establish starvation or the
separate completion obligation. The example uses a fixed, same-edge
source witness and makes no general requirement for cycle equality.
