# 118 · When is a test actually drained?

## Document references · 17 December 2026

* Scheduling rules, Core.RequiredAcceptanceObserved and Core.DrainedTestObservation, plus BF1 and BF2 on complete inventory and transfers.
* Formal architecture guide §11 on optional drained-test diagnostics and §8 on service duration. Compare [097](../rules_097_after_acceptance/README.md) for what can happen after acceptance.

## Run both builds

After sourcing the kit environment, run `./build.sh && ./sim_sc` here.
Repeat with `./build.sh -D__SYNTHESIS__ && ./sim_sc`. Pass a filename
stem to `./sim_sc` to save a VCD. See the [suite notes](../SCHEDULING_EXAMPLES.md).

## Four checks at a completed edge

The acceptance contract R selects the first acknowledgment and requires
byte 11. A job also produces a deferred write of its byte plus 64. The
testbench samples the updated state after each edge and checks that
admissions equal the sum of FIFO occupancy, reader prefetch, active work
and delivered effects. An active job and its held write count only once.

A drained observation requires acceptance, empty inventory, no remaining
blocking operation except the reader's Pop on an empty channel, and no
future stimulus. The last condition comes from the fixed driver program.
Merely seeing valid low cannot establish it.

| Trial | First acceptance | Deferred transfers | First drained observation |
|---|---:|---|---:|
| single | 3 | 8 | 8 |
| more | 3 | 8, 16 | 16 |
| held | 3 | none | none |
| wrong | none | 8 | none |

The input FIFO is empty on edge 3 in all trials. On edge 8 in the more
trial the pending reader has nothing to do, yet the next input is still
scheduled for edge 11. The held trial never grants the write in this
experiment. The wrong trial drains the hardware but acknowledges 0.
Both builds check through edge 19. This optional diagnostic says nothing
about the eventual progress of other executions.
