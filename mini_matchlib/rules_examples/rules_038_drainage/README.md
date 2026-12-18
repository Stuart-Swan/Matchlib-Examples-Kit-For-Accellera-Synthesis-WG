# 038 · Drainage after a transient opening

## Document references · 17 December 2026

* Scheduling rules Appendix R.6, “Drainage after a transient opening” and “Compression and restart.” See B.OF.Drain, B.OF.Upstream, B.OF.Service and Core.16(2),(5).
* Formal architecture guide §9, “What the controller must do,” especially “Three stages and two iterations.” See §3, “What can continue while P is blocked?”

## Run both builds

After sourcing the kit environment, run `./build.sh && ./sim_sc` here.
Repeat with `./build.sh -D__SYNTHESIS__ && ./sim_sc`. Pass a filename
stem to `./sim_sc` to save a VCD. See the [suite notes](../SCHEDULING_EXAMPLES.md).

## Two iterations and three stages

The test starts at the guide's cut. Older X (ID 1, operand 12) is in
stage 1. Younger Y (ID 2, operand 23) is in stage 0. Both occurrences
are complete there. Stage 2 is empty. A move requires a destination
that was empty on entry to the edge. On edge 1 only X moves.
Its new stage requires a blocking Pop on an explicit rendezvous.

| Instance | First move of Y | Expected outcome |
|---|---:|---|
| wait_open | None | X has no input. Y can remain in stage 0. |
| compressed | 3 | Moving Y to stage 1 preserves its identity, operand and source position. |
| illegal | 3 | Same locations and operands. The move also reaches a prohibited later operation. Reject. |
| restart | 6 | Input 41 arrives on 5. X exits on 6. Y exits on 8. |
| compressed_restart | 3 | Earlier relocation leads to the same two exit edges. |
| stuck_x | 6 | The final occurrence X is complete and never leaves. Reject. |
| stuck_y | None | X exits but Y stays in stage 0 without an obstruction. Reject. |

The source interpretation is fixed per controller. The signal reached
marks the extra source operation in illegal. All moves must preserve
the owner and operand together.

## Reverse the location of the blockage

In upstream_wait and global_stall, X starts complete in the final stage
and Y waits for the input in stage 0. X leaves on 1 in the first case.
The global controller freezes X as well. It fails B.OF.Upstream.

## How the test distinguishes waiting from refusal

The peer supplies one word on 5 or is permanently inactive. It has
terminated before the fixed point checks on 10 and 11. Clocks and
controller updates continue. The monitor compares every controller
register, payload and peer input across a full transition. With the
same update law, fixed inputs and no remaining timer, that state
repeats. Scanning from the last stage back identifies complete work
that can remain stuck with no incomplete work downstream. The test
uses no universal cycle bound. Waiting for a permanently absent input
supplies no Appendix K completion claim.
