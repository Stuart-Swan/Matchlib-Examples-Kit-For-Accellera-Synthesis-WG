# 105 · Two independent anchors on the same edge

## Document references · 17 December 2026

* Scheduling rules, Appendix S.5, “FIFO and anchor checks”, O4 snapshot qualification, Core.RegisteredAnchorBatch and R2/E2.
* Formal architecture guide §5, “Which synchronization anchors a signal Write?”, including the 0 to 15 example.

## Run both builds

After sourcing the kit environment, run `./build.sh && ./sim_sc` here.
Repeat with `./build.sh -D__SYNTHESIS__ && ./sim_sc`. Pass a filename
stem to `./sim_sc` to save a VCD. See the [suite notes](../SCHEDULING_EXAMPLES.md).

## Freeze the sample before visiting either completion

A writer establishes the drive during edge 1's evaluation for its next
unary wait. A different process samples the signal at its own edge-2
wait. There is no paired sync. The testbench saves the prior value before
the update, records the writer's presence and executed Writes, and freezes
the last drive or retained value before visiting either descriptor.
It runs the completion calculation in both orders and checks the captured
value, retained value and number of completions against the two threads.
These permutations are explicit testbench evaluations. They do not rely
on changing the SystemC kernel's scheduling order.

| Trial | Prior | Writes at the anchor | Both orders and edge-3 output | Incremental reader first |
|---|---:|---|---:|---:|
| rise | 0 | 15 | 15 | 0 |
| fall | 31 | 2 | 2 | 31 |
| equal | 7 | 7 | 7 | 7 |
| absent | 23 | no writer completion | 23 | 23 |
| empty | 42 | writer completes without a Write | 42 | 42 |
| last | 9 | 85 then 27 | 27 | 9 |
| restored | 4 | 85 then 4 | 4 | 4 |

The incremental control installs the drive only as it visits the writer.
Its final retained value is always right, yet a reader visited first
gets the wrong sample in three trials. The other trials check presence,
absence and supersession even when a value comparison alone is insensitive.
Both port modes use the same independent anchors.
