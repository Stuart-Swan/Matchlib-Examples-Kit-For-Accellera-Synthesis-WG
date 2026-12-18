# 083 · Alternating result slots for an atomic pair

## Document references · 17 December 2026

* Scheduling rules Appendix Q, Q.CT.LogicalPair, “II=1-capable result-storage alternatives”, and the following pair completion clause. See Core.16, E3 and K.CT.GroupSerialWitness.
* Formal architecture guide §5, “Atomic return with separate storage” and the following discussion of alternating slots. Compare [016 · Single result slot](../rules_016_single_result/README.md) and [017 · Paired pipeline rate](../rules_017_pair_rate/README.md).

## Run both builds

After sourcing the kit environment, run `./build.sh && ./sim_sc` here.
Repeat with `./build.sh -D__SYNTHESIS__ && ./sim_sc`. Pass a filename
stem to `./sim_sc` to save a VCD. See the [suite notes](../SCHEDULING_EXAMPLES.md).

## Reserve before retiring either member

Two ordinary blocking producers feed separate depth-two FIFOs and
one registered position per path. The first Pop pair reserves U0 on
edge 1. Both old terminal values arrive for joint retirement on edge 3.
Pair j uses U[j mod 2] and holds its result until the dependent Push
commits. The data is the unsigned eight-bit sum. The first two pairs,
(250, 9) and (1, 2), both produce 3, so each slot also carries an owner.

All atomic ready, valid and data paths are explicit. The controller
uses an overlap schedule in the default build. With __SYNTHESIS__
it explicitly waits for the previous output commitment before issuing
the next pair. Both builds retain the two physical slots. This isolates
the schedule choice from hidden port buffering.

| Build | Sink | Pair retirements | Output transfers |
|---|---|---|---|
| Default | ready | 3–8 | 4–9 |
| Default | held through 6 | 3, 4, 8, 9, 10, 11 | 7–12 |
| Policy S | ready | 3, 5, 7, 9, 11, 13 | 4, 6, 8, 10, 12, 14 |
| Policy S | held through 6 | 3, 8, 10, 12, 14, 16 | 7, 9, 11, 13, 15, 17 |

On edge 4 of default flow, Push 0 releases U0 while Pair 1 fills U1.
The next request reserves U0 for edge 5. With backpressure, Pair 1
still retires on 4 in the same window as the first Push offer. Both
slots are then full. U0 releases on 7, so Pair 2 can first use it on
8. The test checks every reservation, owner, stored sum, held output
and input balance. This is a timing example under the stated supply
and service schedules. It gives no universal rate guarantee.
