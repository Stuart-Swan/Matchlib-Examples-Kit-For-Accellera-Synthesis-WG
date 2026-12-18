# 030 · FIFO order and the completion witness floor

## Document references · 17 December 2026

* Scheduling rules Appendix S.5, first two FIFO tests in “FIFO and anchor checks.” See E4, J.RequiredOrderBasis, Appendix K on the witness floor g and Appendix H §3 on input skid buffering.
* Formal architecture guide §2, “Three kinds of order,” especially “Ordinary FIFO order” and the depth-two example with g=1.

## Run both builds

After sourcing the kit environment, run `./build.sh && ./sim_sc` here.
Repeat with `./build.sh -D__SYNTHESIS__ && ./sim_sc`. Pass a filename
stem to `./sim_sc` to save a VCD. See the [suite notes](../SCHEDULING_EXAMPLES.md).

## Observe the FIFO pins

The writer makes consecutive library Push calls for 0x61 and 0x62.
Retain the two admissions P0 and P1 and the two retirements D0 and D1
of an initially empty FIFO. The first three trials control the reader
pins directly. The last uses the normal library Pop calls.

| Trial | Depth | P0, P1 | D0, D1 | Reader receives the words |
|---|---|---|---|---|
| two_first | 2 | 1, 2 | 3, 4 | 3, 4 |
| interior | 2 | 1, 2 | 2, 3 | 2, 3 |
| one_slot | 1 | 1, 3 | 2, 4 | 2, 4 |
| library, default | 2 | 1, 2 | 2, 4 | 3, 4 |
| library, Policy S | 2 | 1, 2 | 4, 5 | 4, 5 |

The interior trial transfers the old head on the same edge as P1.
The one-slot FIFO starts that edge full. D0 cannot make space for P1
until the next edge. In the library trial the reader calls Pop at
edge 3. The default skid can already hold the first word. That storage
is on the reader side of the measured FIFO.

## Compute the order separately

For these four groups, the depth-two generators order P0 before P1,
D0 before D1 and each admission before its matching retirement.
P1 and D0 have no required order between them. Six down-closed
subsets survive, including the two-admission prefix. At depth one,
the capacity generator adds D0 before P1. Five subsets survive.
Every required FIFO edge must advance the observed clock.

The monitor copies the graph for the Appendix K prerequisite check.
A witness using g=1 requires D0 before P1 even for the depth-two
FIFO. That prerequisite neither changes the measured FIFO capacity
nor inserts an edge into Appendix J. The example checks this local
prerequisite only. It does not construct a full completion witness.
