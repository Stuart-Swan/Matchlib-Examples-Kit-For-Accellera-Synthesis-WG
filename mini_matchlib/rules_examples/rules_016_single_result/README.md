# 016 · One reserved result slot for two atomic Pops

## Document references · 17 December 2026

* Formal architecture guide §5, “Finite input groups and physical representation,” especially “Atomic return with separate storage” and the following single-slot timing argument.
* Scheduling rules Appendix Q, Q.CT.LogicalInputGroup “Single reserved-empty result,” Q.CT.InputGroupRepresentation and Q.CT.LogicalPair “Result-storage timing and rate scope.”

## Run both builds

After sourcing the kit environment, run `./build.sh && ./sim_sc` here.
Repeat with `./build.sh -D__SYNTHESIS__ && ./sim_sc`. Pass a filename
stem to `./sim_sc` to save a VCD. See the [suite notes](../SCHEDULING_EXAMPLES.md).

## Reproduce the arithmetic and the issue bound

Each independent path has a depth-two input FIFO followed by one
replaceable register. Both representations are the identity. The pair
has one owner and two distinct Pop keys. Each ready requires the other
terminal valid. A single pending request reserves the empty result
register U, even while inputs are absent.

The guide's first pair is (250, 9). Both old words retire on edge 3.
The eight-bit sum is 3. The physical computation writes U on that edge.
Its dependent Push can first transfer on 4. Even with output ready, U
is occupied at the start of 4, so the second pair can first issue on 5.

| Trial | Pair issue edges | Pair retirement edges | Output Push edges |
|---|---|---|---|
| flow | 1, 5, 7, 9 | 3, 5, 7, 9 | 4, 6, 8, 10 |
| held | 1, 8, 10, 12 | 3, 8, 10, 12 | 7, 9, 11, 13 |

In the second trial the output blocks on 4–6. The monitor checks the
held value on every sample and rejects reuse of U on the releasing edge.
The next input pair (1, 2) also produces 3. A result-only test could
miss a change of owner. The checker compares both input legs against
their admitted sequence and checks each path's inventory.

The testbench also compares the actual addition function against modulo
256 on all 65,536 byte pairs. The timing checks are for the two finite
runs. Explicit output pins keep the release point identical in both
builds. See example 017 for the distinct stage-3/stage-4 schedule.
