# 098 · What does watchdog expiry establish?

## Document references · 17 December 2026

* Scheduling rules Appendix L, “Interpreting replay results”, especially “Timeout inferences” and “Watchdogs”. See also Core.DeclaredTerminal.
* Formal architecture guide §10, the entries “Expiry alone”, “Missed guarantee” and “No admissible witness”, and the instructions for recording an expiry.

## Run both builds

After sourcing the kit environment, run `./build.sh && ./sim_sc` here.
Repeat with `./build.sh -D__SYNTHESIS__ && ./sim_sc`. Pass a filename
stem to `./sim_sc` to save a VCD. See the [suite notes](../SCHEDULING_EXAMPLES.md).

## Two clocks for one comparison

The model keeps running independently when a comparison stops. A request
carrying 41 transfers on edge 2. The responder holds 42 from edge 3.
The declared source domain contains exactly two deterministic schedules.
The sink accepts on 4 or on 7. Each execution has one transaction and
no retries. Compare the ordered request and reply records without their
timestamps. Check any separate completion deadline against clock time.

The early run matches (41,42) before the watchdog expires. The late run
has one pending reply and one outstanding record on 5. The monitor stops
each unresolved comparison on that edge and prints its target, last
validated edge, pending status, outstanding count, bound and verdict.
A zero bound means there is no independent deadline.

| Late comparison | Validated through | Verdict at 5 |
|---|---:|---|
| Target 42, no promise | 5 | Unresolved |
| Target 42, reply due by 5 | 5 | The reply deadline was missed |
| Same deadline, edge 5 missing | 4 | Unresolved |
| Target 43, no promise | 5 | Unresolved |

The deadline is a separate performance check. A violation cannot remove
the late run from the comparison domain. The VCD shows the independent
live record reaching two transfers while the original frozen record
remains at one. A fresh comparison of the intact recording finds 42 on
edge 7. It cannot rewrite the earlier watchdog result.

For target 43, the early mismatch alone leaves one schedule to inspect.
The separate exhaustive check rejects both completed records through 7.
The exclusion is limited to these two schedules. It uses their complete
records and the single-transaction specification. Expiry alone cannot
supply that result or establish deadlock.
