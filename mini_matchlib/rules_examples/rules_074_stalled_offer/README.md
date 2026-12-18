# 074 · A stalled Push must retain its descriptor

## Document references · 17 December 2026

* Scheduling rules Appendix N, “Diagnosing a stalled or illegal transfer”, the outstanding blocking request row. See Core.IC(1), Core.16(3), RW2 and RBP1.
* Formal architecture guide §3, “Scheduling and request attribution” and “What can continue while P is blocked?”. See also §5 on the RBP0 reset protocol.

## Run both builds

After sourcing the kit environment, run `./build.sh && ./sim_sc` here.
Repeat with `./build.sh -D__SYNTHESIS__ && ./sim_sc`. Pass a filename
stem to `./sim_sc` to save a VCD. See the [suite notes](../SCHEDULING_EXAMPLES.md).

## One word and five request histories

A blocking Push offers 42 on edge 2. Its peer waits until edge 7.
The explicit link has no queue or intermediate gate. The checker
saves the first request's byte and owner, then follows them until the
commit or an affecting reset. There is one call per epoch.

| Trial | Edge 5 | Owner at commit | Expected first fault |
|---|---|---|---|
| stable | original request held | 1 | none |
| drop | valid goes low | 1 | 5, withdrawal |
| byte | data changes to 43 | 1 | 5, payload |
| tag | owner changes to 9 | 1 | 5, ownership |
| reset | no offer during restart | 2 | none |

In reset, an active-low synchronous reset covers both link endpoints
on edge 4. It cancels the pending call, with no transfer. The new call
is visible on edge 6. Drop has identical ready, valid and data samples
without any cancellation authority. Tag and stable also match on all
link samples. The test checks both equalities directly.

All trials deliver 42 once. The three faulty runs restore the original
descriptor before the handshake. Diagnosis codes 1, 2 and 3 denote
withdrawal, payload change and reassignment. Both builds expose the
same pins. The observation process remains outside the local reset.
