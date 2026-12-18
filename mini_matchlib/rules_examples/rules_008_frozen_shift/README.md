# 008 · A full shift with simultaneous replacement

## Document references · 17 December 2026

* Scheduling rules Appendix Q, Q.CT.InputStagingResidue, “Two-location frozen replacement residue” and “Two-location canonical-order projection.”
* Formal architecture guide §12, “How a two-location staging example connects movement, observation and reset.” See §4 for the limit on old-empty FIFO arguments and §2 for ordinary FIFO order.

## Run both builds

After sourcing the kit environment, run `./build.sh && ./sim_sc` here.
Repeat with `./build.sh -D__SYNTHESIS__ && ./sim_sc`. Pass a filename
stem to `./sim_sc` to save a VCD. See the [suite notes](../SCHEDULING_EXAMPLES.md).

## Reproduce the numerical example

The producer sends words 0 through 5. An ordinary depth-two ingress FIFO
feeds two replaceable registered slots a and b. The output registers are b.
Inputs start empty. In the flowing trial the first three edges establish
the document's starting state naturally.

| On edge 4 | Old resident | Action | Result after the edge |
|---|---|---|---|
| Ingress Q | [2] | Admit 3 and capture 2 into a | [3] |
| a | 1 | Move 1 to b and accept 2 | 2 |
| b | 0 | Retire 0 and accept 1 | 1 |

All four actions use old payloads. The DUT selects them from one snapshot.
The console prints them in column order with -1 for an absent action.
The column order has no scheduling significance.

The paused trial withholds the consumer through edge 5. At the start of
edge 6 the ingress is full. Retirement, movement and capture resume together,
but word 4 must still wait until edge 7 for admission. Only a and b allow
same-edge replacement of a full location. The consumer drives the selected
retirement boundary explicitly in both builds.

## Check the projected order

The testbench records the observed cycle and payload of every action.
`order.h` checks the document's supply, passage and release dependencies
at every completed edge. It takes transitive closure **before** hiding
Capture and Move. It compares every retained pair against a separately
constructed FIFO graph with capacity 2 + 2 = 4.

Retire 0 and Admit 3 remain incomparable, even in the paused run where
their timestamps differ. The first capacity path from Retire 0 to a new
admission ends at Admit 4. This tests the specified generator inventories
on two finite executions. It does not imply identical handshake timing
for the staged component and an arbitrary depth-four FIFO.
