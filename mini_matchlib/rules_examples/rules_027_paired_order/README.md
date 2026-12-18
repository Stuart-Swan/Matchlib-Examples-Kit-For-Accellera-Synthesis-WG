# 027 · Hiding an atomic paired barrier

## Document references · 17 December 2026

* Scheduling rules Appendix R.6, “Successful poll before a paired barrier,” Appendix G on causal dependence, E4, E5, J.RequiredOrderBasis and J.RawGroupRelation.
* Formal architecture guide §2, “From completed units to canonical history” and “Three kinds of order,” especially “A hidden barrier.”

## Run both builds

After sourcing the kit environment, run `./build.sh && ./sim_sc` here.
Repeat with `./build.sh -D__SYNTHESIS__ && ./sim_sc`. Pass a filename
stem to `./sim_sc` to save a VCD. See the [suite notes](../SCHEDULING_EXAMPLES.md).

## Identical clocks, different paths

The sender admits 0x31 to FIFO A on edge 1 (P) and holds its sync offer
on edges 2 and 3. The peer accepts on edge 3. One mini_matchlib sync
handshake completes both endpoints as one group S. The peer first
issues T on edge 4. Its destination is FIFO B except in the final trial,
where it reads back P from A. Both FIFOs are initially empty with depth 1.

| P | T | Required path from P to T after hiding S | Ideals of P and T |
|---|---|---|---|
| PushNB | PushNB or Push to B | None | 4 |
| Push | PushNB or Push to B | P through S to T | 3 |
| PushNB | Pop from A | P to T by FIFO matching | 3 |

The physical checks cover request and decision clocks, data and both
endpoints leaving the barrier together. The monitor then constructs two
graphs from the committed groups and declared local paths. Appendix G
gives a causal path from P to T in all five cases. E5 gives S before T
in every case, but P before S only for the blocking predecessor. E4
contributes independently when T consumes P. The monitor closes the
canonical graph before removing the entire paired group. Projecting
first would lose the blocking path.

Both builds use the library sync operations. The message endpoints use
[attempt.h](../rules_common/attempt.h) and the corresponding Pop code
to place the tests at the FIFO pins. The explicit DIRECT_PORT pins keep
an input skid from reading A before the peer issues T.
