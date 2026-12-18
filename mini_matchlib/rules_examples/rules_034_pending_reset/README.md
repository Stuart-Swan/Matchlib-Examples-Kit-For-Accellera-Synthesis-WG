# 034 · A pending signal Write at reset

## Document references · 17 December 2026

* Scheduling rules, “Pending Writes and reset,” “Ordinary sequential signal value at an anchor,” “Reset-edge order” and “Event domains.” See R2/E2, Core.SyncProtocol SP4 and RW4–RW5.
* Formal architecture guide §5, “What survives an affecting reset,” especially the table on sequential signal Writes.

## Run both builds

After sourcing the kit environment, run `./build.sh && ./sim_sc` here.
Repeat with `./build.sh -D__SYNTHESIS__ && ./sim_sc`. Pass a filename
stem to `./sim_sc` to save a VCD. See the [suite notes](../SCHEDULING_EXAMPLES.md).

## Before the anchor

The held signal starts at 9. After the initial wait on edge 1 the
writer assigns 17 and then 29 to its pending value. The next anchor
is a single paired sync. An independent receiver samples the signal
on every edge. While the sync waits, the receiver must keep seeing 9.
Only the final assignment can supply a Write on the completing edge.

| Trial | Edge 4 sample | Held after 4 | Write history through 8 |
|---|---:|---:|---|
| open | 9 | 9 | None. The prefix ends with 29 pending. |
| cancel | 9 | 0 | None. Reset-only priority suppresses completion. |
| earlier | 29 | 0 | Write(29) on 3 survives reset on 4. |
| tied | 29 | 0 | Write(29) on 4 precedes RESET on that edge. |
| remote | 9 | 9 | Only the independent counter resets. Write(29) completes on 6. |
| unmatched | 9 | 0 | The edge allows transfer but has no peer. Reset cancels the Write. |

## What is sampled

The explicit sync pins determine whether the pending drive is established
for the current edge. The monitor compares the pre-edge drive, the
receiver's captured value and the post-edge retained register separately.
A local reset initializes that register to 0. The receiver is outside the
reset scope. The writer's fresh START on 5 cannot inherit either private
assignment. The monitor retains all completed Writes across local reset.

Both builds use the same sampled reset protocol. The open trial ends
without a release or cancellation. No future anchor is inferred.
