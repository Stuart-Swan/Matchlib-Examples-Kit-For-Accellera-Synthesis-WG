# 059 · PushNB decisions at an atomic JoinFire

## Document references · 17 December 2026

* Scheduling rules Appendix J, “Ready equations for the worked JoinFire,” “Requests and decisions” and J.ElaboratedNBDecisionBinding. See Core.11, Core.NBDecision and Appendix S.6, “Boundary and synchronization checks.”
* Formal architecture guide §3, “Ready when the producer is idle” and “JoinFire example.” See also §4, “Following the pair.”

## Run both builds

After sourcing the kit environment, run `./build.sh && ./sim_sc` here.
Repeat with `./build.sh -D__SYNTHESIS__ && ./sim_sc`. Pass a filename
stem to `./sim_sc` to save a VCD. See the [suite notes](../SCHEDULING_EXAMPLES.md).

## A decision is local to its original sample

This isolates the admission side of [example 001](../rules_001_join_fire/README.md)
and drains the packed word directly. The join explicitly drives both
input ready signals and the output valid and data. Each ready requires
the other request, the gate and space in the old one-word slot. The
two input handshakes must equal the one admission. A is the high byte.

| Edge | A request | B request | Ready A/B | Result |
|---|---|---|---|---|
| 1 | NB 3 | Idle | 0/1 | A fails, B has no decision |
| 2 | NB 4 | NB 5 | 1/1 | Both succeed, store 0x0405 |
| 3 | NB 6 | NB 7 | 0/0 | Both fail, drain 0x0405 |
| 4 | Blocking 8 | NB 9 | 0/0 | Gate closed, B fails |
| 5 | Still 8 | Idle | 0/1 | A pending, B has no decision |
| 6 | Still 8 | NB 11 | 1/1 | Both complete, store 0x080b |
| 7 | Idle | Idle | 0/0 | Drain 0x080b |

The monitor checks per-caller results, including the idle leg's ready
level. Edge 3 cannot be reconsidered after the drain. On edge 4 only
the non-blocking call retires. The stored success masks use one bit
per call in local order, starting at bit zero. A ends at 10 and B at 9.

The producers use [attempt.h](../rules_common/attempt.h) for serial
PushNB and Push calls in Policy S and explicit attempts in DIRECT_PORT.
The slot and coupler equations use the same physical boundary in both.
