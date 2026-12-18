# 065 · Current and future capacity at a joint commit

## Document references · 17 December 2026

* Scheduling rules Appendix R.6, “Shared gate and joint commit,” Appendix M.7a “BF3 shared ready,” Q.1(e), Q.CT.Epoch and Core.16(7).
* Formal architecture guide §9, “Checking the controller,” and §11, “Shared ready.” See also §3, “Which ready stays low?”

## Run both builds

After sourcing the kit environment, run `./build.sh && ./sim_sc` here.
Repeat with `./build.sh -D__SYNTHESIS__ && ./sim_sc`. Pass a filename
stem to `./sim_sc` to save a VCD. See the [suite notes](../SCHEDULING_EXAMPLES.md).

## Inspect both terms and the storage update

This extends [example 012](../rules_012_frame_gate/README.md). A shared
producer uses one bank for the current interval and a separate bank
reserved for the next. The monitor checks the actual selection and old
space behind each ready term. Combined ready is their logical OR.
The storage update gives the current bank priority on overlap.

The filler 17 enters on 1. The controller reaches and prepares the
barrier with the current request for 42 by sample 2. The peer holds
valid. On 2–4 the current allocation remains necessary despite the
full bank. The filler drains on 4. On 5 the old current allocation
can serve 42 and the prepared barrier can complete together. The
following request for 73 first uses the second bank on 6. The stored
words drain in order on 7 and 8.

| Trial | First rejection | Pin-level consequence |
|---|---|---|
| correct | None | Current Push and sync on 5 |
| revoked | 3 | Current selection lost while full. Ready stays low. |
| leak | 5 | Both terms high while sync is pending. Ready stays high. |
| early | 5 | Predicted close disables the current Push but the sync fires. |

The first three trials have identical admission, delivery and barrier
histories. Only the first passes both allocation checks. In early the
monitor retains the sampled sync and reports the missing predecessor.
The outstanding 42 cannot use the next bank to repair the violation.

The explicit ready, valid and data equations use old bank contents
on every edge. The monitor checks every word against an independent
queue, the two occupancy bits and the declared closing sample. The
peer uses a blocking mini_matchlib sync call in both builds.
