# 096 · Which value is visible on the second edge?

## Document references · 17 December 2026

* Scheduling rules, “An Analogy from RTL Synthesis”, the input1 + 10 example and the following cycle-level anchoring convention. See RULE 1 and Appendix G R2/E2.
* Formal architecture guide §5, “Which value does the receiver see?” and the following single-writer rule.

## Run both builds

After sourcing the kit environment, run `./build.sh && ./sim_sc` here.
Repeat with `./build.sh -D__SYNTHESIS__ && ./sim_sc`. Pass a filename
stem to `./sim_sc` to save a VCD. See the [suite notes](../SCHEDULING_EXAMPLES.md).

## The source example

The driver supplies 5 for edge 1. The writer reads it on that edge and
assigns 15 to output1 before its next wait. A diagnostic read in the same
evaluation still sees 0. After the SystemC signal update, 15 is present
for the receiving process on edge 2. The Write and the receiving Read
share edge 2 as their logical timestamp. The receiver adds 1, with its
own Write due on edge 3. A separate library report carries the captured
edge-2 value on edge 4.

| Trial | output1 at 2 | output1 at 3 | Derived at 3 | Report |
|---|---:|---:|---:|---:|
| Single assignment | 15 | 15 | 16 | 15 |
| Second assignment from the new input | 15 | 25 | 16 | 15 |
| Extra wait before the first assignment | 0 | 15 | 1 | 0 |

The second trial schedules the next assignment as the receiver samples
the first. The receiver must still capture 15 regardless of process order.
The last trial changes the source by inserting a wait. Its eventual value
of 15 cannot satisfy the original edge-2 requirement. The checker must
report the disagreement on 2. It distinguishes pre-edge samples, updated
signal levels and the real synchronization anchors in both builds.
