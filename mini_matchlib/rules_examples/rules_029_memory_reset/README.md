# 029 · A memory fence on the reset edge

## Document references · 17 December 2026

* Scheduling rules Appendix R.6, “Memory fence at reset.” See Core.MemSyncOrder, “Reset and termination,” Core.SyncProtocol SP4 and SP6, and RW4.
* Formal architecture guide §5, “Memory fences on unfinished prefixes,” “Reset” and “What survives an affecting reset.”

## Run both builds

After sourcing the kit environment, run `./build.sh && ./sim_sc` here.
Repeat with `./build.sh -D__SYNTHESIS__ && ./sim_sc`. Pass a filename
stem to `./sim_sc` to save a VCD. See the [suite notes](../SCHEDULING_EXAMPLES.md).

## Two owners of the same source pattern

Each row runs once for a paired handshake and once for a unary wait.
The owner writes the low byte on edge 3. The synchronization is pending
on edge 4. Its peer becomes ready on 5, or the unary target clock
arrives on 5. The store requires a high byte as well. The owner reset
is a one-edge sampled input on edge 5. It leaves RAM and the history
monitor running. An independent counter has its own reset input.

| Trial suffix | Disposition on 5 | Old sync clock | Old fence outcome |
|---|---|---|---|
| cancel | A reset-only edge suppresses the transfer and cancels the pending occurrence | None | No deadline |
| keep | The sync and high byte both commit before the owner restarts | 5 | Accept |
| drop | The sync commits but the required high byte is canceled | 5 | Reject at close of 5 |
| remote | Only the unrelated counter resets | 5 | Accept |
| clean | Neither reset is asserted | 5 | Accept |

The paired controller drives the two sync pins explicitly. The unary
controller uses its own clocked wait and release pulse. Both sync pins
stay low throughout the unary trials. The declared priority controls
the request before sampling. The checker records the actual transfer
or release and the retired byte against the pre-edge epoch.

## Why the second occurrence matters

After a local reset the same site writes a different word on edges 7
and 8 and completes the new synchronization on 8. Its final RAM value
is always 0xc3d4. A separate audit for each occurrence keeps the old
cancellation, success or failure intact. The unaffected runs finish
with 0xa1b2 and never enter a new epoch. The RAM and fence checker
are shared with [example 028](../rules_028_memory_fence/README.md).

Both builds use explicit memory pins and the same reset priority.
This is a sampled model of the declared dispositions. It makes no
assumption about the reset priority of a particular generated RTL block.
