# 064 · Protecting access before Issue

## Document references · 17 December 2026

* Scheduling rules Appendix R.6, “Gate protection before Issue,” B.CT.Sync, B.CT.Restore, Core.16 “RTL reach of a synchronization,” and Q.CT.Epoch “Protection through retirement.”
* Formal architecture guide §9, “Where placement and service can fail,” specifically “Why the fence alone is insufficient” and “Checking the controller.” See also §11, “Idle check under BF3.”

## Run both builds

After sourcing the kit environment, run `./build.sh && ./sim_sc` here.
Repeat with `./build.sh -D__SYNTHESIS__ && ./sim_sc`. Pass a filename
stem to `./sim_sc` to save a VCD. See the [suite notes](../SCHEDULING_EXAMPLES.md).

## No capacity is reserved for the next interval

The target q has restored access. The ordinary controller reaches q on
edge 1 and reaches and prepares the closing sync s on 2. Its descriptor
is fixed independently of q's result. The owner asserts sync valid
on 3. The peer can offer sync ready only after receiving the word,
so the early offer is safe with respect to the fence.

The data channel is a rendezvous. Its actual ready is external service
AND the current allocation. Service becomes available on 5. With the
allocation intact, q sends 58 on 5 and s completes on 6. The timing of
the initial q request varies independently.

| Trial | Issue of q | First rejected edge | Cause |
|---|---:|---:|---|
| delay | 4 | None | Allocation retained through preparation |
| issued | 2 | None | Prepared before the blocking snapshot |
| reach_loss | 4 | 2 | Allocation removed at reach of s |
| offer_loss | 4 | 3 | Allocation removed at the first offer |
| issued_loss | 2 | 3 | Same loss with q already asserted |
| marker | 4 | 1 | s marked reached before q |

The marker control still completes both transfers. Its control mapping
fails independently of resource access. For each loss case the gate
remains closed, q remains asserted and the peer cannot reach its sync.
The controller never commits s prematurely. The allocation error is
already detectable without waiting for a timeout.

The monitor checks through edge 9. Zero in a printed completion field
denotes absence. The model uses a direct message boundary with the
peer's library sync call. The scripted early reach is a local controller
assumption. These checks establish no general progress or service bound.
