# 062 · A pending sync and the first Issue after it

## Document references · 17 December 2026

* Scheduling rules Appendix R.6, “Open prefixes and issue order,” Appendix S.5, “Partial timestamps,” Appendix G R3 and E5, and Core.SyncFenceOrder.
* Formal architecture guide §3, “Scheduling and request attribution,” specifically the Policy L example with the Push and synchronization completing on edge 6.

## Run both builds

After sourcing the kit environment, run `./build.sh && ./sim_sc` here.
Repeat with `./build.sh -D__SYNTHESIS__ && ./sim_sc`. Pass a filename
stem to `./sim_sc` to save a VCD. See the [suite notes](../SCHEDULING_EXAMPLES.md).

## The two sides of the boundary

A blocking Push of 42 and an independently prepared unary wait s are
pending from edge 2. A filler of 17 occupies the one-entry FIFO.
In the completing runs the filler drains on edge 5. With old space
now available, the Push and wait complete together on 6. The checker
accounts for the Push before interval advance. The word leaves the
buffer on 8. The next Push uses a separate channel and transfers 73 on
9 regardless of its Issue time.

| Trial | Preceding Push | Wait completion | Next Issue | Expected E5 result |
|---|---|---|---|---|
| joint | 6 | 6 | 7 | Accept |
| early | 6 | 6 | 5 | Reject while pending |
| tie | 6 | 6 | 6 | Reject on same edge |
| empty | None | 6 | 7 | Accept |
| empty_early | None | 6 | 5 | Reject while pending |
| empty_tie | None | 6 | 6 | Reject on same edge |
| pending | Outstanding | Outstanding | None | Accept open prefix |
| reset | Canceled | Canceled | None | Accept cancellation |

The empty trials omit both the filler and the preceding call. Their
unary release still requires the clock enable on 6. The test observes
only target messages in the projected log. Hiding s leaves identical
message histories within each completing trio. The independent E5 test
uses the actual wait and Issues, including calls still pending at a cut.

In pending neither prerequisite becomes available through edge 10.
Reset instead uses reset-only priority from edge 5. The old pending
state exists at entry, then the controller and FIFO clear together.
No completion time is assigned to either canceled operation. A zero
in the console means that the corresponding event is absent.

The controller implements the guide's overlapped timing explicitly
on pins in both builds. The port flag does not schedule a sequential
C++ wait to overlap a Push. The controls isolate the E5 test, without
asserting that their other scheduling obligations all hold.
