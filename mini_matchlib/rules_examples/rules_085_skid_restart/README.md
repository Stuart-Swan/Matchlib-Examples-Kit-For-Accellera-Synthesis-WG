# 085 · Reset between prefetch and the Pop call

**Supplemental experiment.** The test and timing choices below extend the cited rules.

## Document references · 17 December 2026

* Scheduling rules Appendix H §3 on default input skid buffers, Core.PolicyS-Sim, Core.RegisteredResetBatch RBP0–RBP2, RW2–RW4 and the inventory principle in J.BlockedPipelineReset.
* Formal architecture guide §5, “What is still live when RESET arrives?” and §11, “BF1. Storage completeness”. Compare [004 · Blocked pipeline reset](../rules_004_blocked_reset/README.md).

## Run both builds

After sourcing the kit environment, run `./build.sh && ./sim_sc` here.
Repeat with `./build.sh -D__SYNTHESIS__ && ./sim_sc`. Pass a filename
stem to `./sim_sc` to save a VCD. See the [suite notes](../SCHEDULING_EXAMPLES.md).

## Where is the live word?

An ordinary blocking producer feeds a depth-one FIFO. The reader uses the
library's normal input port and postpones its blocking Pop. Count two distinct
events, the physical FIFO-to-reader handshake and the return to the caller.
The monitor infers reader inventory from their difference within each epoch.
It does not inspect private library state.

In every trial, the FIFO accepts 0x51 on edge 1. In the default build the
head transfers on edge 2, before the code calls Pop. Under Policy S the
reader waits and the FIFO remains full. No Pop has returned in either case.
RESET on edge 4 covers all endpoints, FIFO and reader storage. It suppresses
transfers and discards one live word. Edge 5 holds reset, edge 6 restarts
the processes and edge 10 reaches the new Pop. The observer survives reset.

## Predictions and checks

| Trial | Build | Fresh admission | Head transfer after reset | Pop returns | Output transfer | Byte |
|---|---|---:|---:|---:|---:|---|
| Early | Default | 7 | 8 | 10 | 11 | 0x62 |
| Early | Policy S | 7 | 11 | 11 | 12 | 0x62 |
| Late | Both | 12 | 13 | 13 | 14 | 0x62 |
| Equal | Both | 12 | 13 | 13 | 14 | 0x51 |

In the equal-byte trial, comparing output data alone would miss a stale
return. The checker requires silence through edge 12 and the new physical
transfer on 13. On each edge it checks this accounting at the Pop boundary.

`admissions = discarded words + returned Pops + FIFO occupancy + reader inventory`

The history retains two admissions, one discard and one returned Pop.
There are two FIFO-to-reader transfers in the default build and one under
Policy S. These timings describe this port configuration and reset policy.
They do not establish equivalence for an arbitrary RTL reset implementation.
