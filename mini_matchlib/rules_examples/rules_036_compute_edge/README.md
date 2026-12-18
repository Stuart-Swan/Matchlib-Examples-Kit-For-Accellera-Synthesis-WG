# 036 · A computation-only edge and the advance decision

## Document references · 17 December 2026

* Scheduling rules Appendix R.6, “Optional interleaving check.” See B.OF.Complete, B.CT.Clock and K.CT.ClockRefinement steps 1–3.
* Formal architecture guide §9, “A computation-only edge” and “Checking the order.”

## Run both builds

After sourcing the kit environment, run `./build.sh && ./sim_sc` here.
Repeat with `./build.sh -D__SYNTHESIS__ && ./sim_sc`. Pass a filename
stem to `./sim_sc` to save a VCD. See the [suite notes](../SCHEDULING_EXAMPLES.md).

## When can the final stage leave?

One final-stage occurrence needs a Pop and one registered operation on
a saved input of 11. The producer pushes 37 into a depth-one FIFO on
edge 3. The consumer retires the Pop on 4. The independent computation
adds 4 to the saved input. A service signal sets its first enabled edge.

| Instance | Computation finishes | Exit | Reason |
|---|---:|---:|---|
| compute_only | 5 | 6 | Edge 5 changes eligibility without any transfer or movement. |
| idle | 6 | 7 | The same edge 5 is idle. |
| old_ready | 3 | 5 | Old-done advancement waits for registered retirement. |
| same_ready | 3 | 4 | Same-edge advancement can count the Pop. |
| same_finish | 4 | 5 | The Pop and computation finish together. The computation was incomplete on entry to edge 4. |

## Independent comparison

The DUT computes both enables from the settled old state. The testbench
also visits retirement, exit and then local computation in sequence.
It checks the predicate before the update and all retained fields after
the update. In compute_only the next exit enable must become true at
the end of 5. In idle it must remain false. The returned byte 37 and
the computed result 15 survive departure as diagnostic records.

The producer uses a library Push. The FIFO consumer uses explicit pins
in both builds. This is a local clock comparison. The service times are
chosen for these trials and impose no general deadline.
