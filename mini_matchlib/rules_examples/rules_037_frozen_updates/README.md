# 037 · Old operands, Pop ownership and replacement

## Document references · 17 December 2026

* Scheduling rules Appendix R.6, “Optional interleaving check.” See B.CT.FIFO, B.CT.Capture, K.CT.HoldingRelation and K.CT.ClockRefinement, especially steps 1 and 3.
* Formal architecture guide §9, “Optional clock refinement” and “Checking the order.”

## Run both builds

After sourcing the kit environment, run `./build.sh && ./sim_sc` here.
Repeat with `./build.sh -D__SYNTHESIS__ && ./sim_sc`. Pass a filename
stem to `./sim_sc` to save a VCD. See the [suite notes](../SCHEDULING_EXAMPLES.md).

## Two successive occupants of one site

A library producer sends 61 and 73 on edges 1 and 2. The depth-two
FIFO can append 73 while removing the old head 61. X and Y each need
one Pop and simultaneous updates a′ = b + 1 and b′ = a + 2. Each
calculation uses the old operands of its own occurrence. The input
return is independent of those operands.

| Edge | Physical action | Register state after the edge |
|---|---|---|
| 1 | Push 61 | X begins with (7,12). |
| 2 | Take 61 and Push 73 | X has (13,9). A delayed retirement keeps 61 in X's slot. |
| 3 | Retire 61 if still outstanding | X leaves. Y starts with its own (20,30). |
| 4 | Take and retire 73 | Y has (31,22). |
| 5 | Y exits | No live occurrence remains. |

The final stage uses same-edge retirement. This allows X to leave on
3 in the delayed trial because its computation was already complete.
In the coincident trials, its computation on 2 prevents departure on 2.

## What the shadow execution checks

* In coincident, the monitor passes the old head through the Pop's own empty slot and consumes it in one simulated edge. There is one physical removal.
* In held, X's slot remains occupied from 2 to 3. Capture alone leaves outstanding credit unchanged. Retirement releases it once.
* In slotless, the direct Pop is legal. The attempt to factor it through a reserved slot must fail. The checker then compares the direct synchronous action.

The monitor compares FIFO contents, held item and owner, both tagged
commits, retirement, register values and occupancy after every edge.
It applies local updates using saved operands and verifies that their
destination still belongs to the saved key. The explicit FIFO head
pins keep the same boundary in both builds.
