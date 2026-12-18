# 024 · Two internal choices and one ordered output stream

## Document references · 17 December 2026

* Scheduling rules Appendix L, L.JointOptionality and “Two examples of omitting more than one snoop,” including L.JointOptionality-Positive and L.JointOptionality-Negative.
* Formal architecture guide §10, “Direct proofs, failed polls and omitted snoops,” especially the final paragraph on simultaneous changes at several sites.

## Run both builds

After sourcing the kit environment, run `./build.sh && ./sim_sc` here.
Repeat with `./build.sh -D__SYNTHESIS__ && ./sim_sc`. Pass a filename
stem to `./sim_sc` to save a VCD. See the [suite notes](../SCHEDULING_EXAMPLES.md).

## Exhaust all four resolutions in each design

The fixed input pair is x = 0x35 and y = 0x26. Each worker writes the
low and high portions of its input into disjoint private registers in
one of two orders. Choice 0 writes low first and choice 1 writes high
first. The Y worker starts one cycle later. Each worker offers its choice
bit on completion. The emitter joins the two offers using explicit
ready, valid and data signals on edge 4. The earlier offer must persist.

The emitter reconstructs x and y only after the join. The high bit
identifies the tag, giving 0x35 for tag 1 and 0xA6 for tag 2. Both
outputs use one depth-two FIFO. The monitor checks the actual private
write order, join membership, Pushes on 5 and 6, and readback on 8 and 9.

| (u,v) | Positive design | Negative design |
|---|---|---|
| (0,0) | 1, 2 | 1, 2 |
| (0,1) | 1, 2 | 1, 2 |
| (1,0) | 1, 2 | 1, 2 |
| (1,1) | 1, 2 | 2, 1 |

## Compare by output ordinal

For each design, compare the empty cut, the first tagged Push and the
two-Push sequence with that design's (0,0) baseline. Physical timing
is checked separately and does not enter these logical comparisons.

The positive design always emits tag 1 first. The negative design has
a legal branch that emits tag 2 first only when both choices are 1.
Both one-site variations agree with the baseline. The joint variation
in the negative design disagrees from the first output onward. FIFO
order preserves that difference. The simulation requires this mismatch.

These eight executions exhaust the binary choices for the fixed input.
They test the omission argument at the selected boundary. A complete
snooping claim would also need the matching base and the other
applicable correspondence obligations.
