# 039 · Iteration entry under continuing service

## Document references · 17 December 2026

* Scheduling rules Appendix R.6, “Entry under service.” See B.OF.Control, B.OF.Entry, B.OF.Order, B.OF.Service and Core.16.
* Formal architecture guide §9, “Entry and placement,” and §3, “When can P launch later work?”

## Run both builds

After sourcing the kit environment, run `./build.sh && ./sim_sc` here.
Repeat with `./build.sh -D__SYNTHESIS__ && ./sim_sc`. Pass a filename
stem to `./sim_sc` to save a VCD. See the [suite notes](../SCHEDULING_EXAMPLES.md).

## Why the entry test restarts

Initially iteration 1 occupies the last stage and 2 the first stage.
Both occurrences are complete. Iteration 1 leaves on edge 1. Iteration
2 moves on 2. The first location now has room for iteration 3 under
the controller's old-space test.

The entry obligation requires continuing control permission, a legal
launch and no incomplete pipeline work. Room affects the chosen launch
edge. It is separate from that three-part obligation. In residual,
iteration 3 enters on 3 as iteration 2 exits.

In interrupted, iteration 2 must Pop in its new location. Its first
blocked sample is on 3. The inherited restriction applies on 4 and
through the launch window on 5, when the input arrives. The next
eligible interval begins on 6. The Pop's actual pins, the inherited
restriction and the new entry are checked separately.

| Trial | Entry of iteration 3 | Check |
|---|---:|---|
| residual | 3 | Drain completed residual work in order. |
| late_control | 5 | Wait for permission. |
| no_permission | None | No entry duty arises. |
| refusal | None | Reject a controller that never admits the continuously permitted iteration. |
| interrupted | 6 | Reapply the obligation after the blockage clears. |
| early | 4 | Reject launch during the block. |
| release | 5 | Reject launch based on a later release in the same cycle. |
| lost_restart | None | Reject refusal after the second eligible interval starts. |

The explicit rendezvous holds the input boundary fixed in both builds.
By edge 12 both drivers have terminated and all clocks continue. If the
full state repeats at a fixed point with the conjunction still true and
no entry, the same controller will refuse forever under these fixed
inputs. The finite observation window alone is never a deadline.
