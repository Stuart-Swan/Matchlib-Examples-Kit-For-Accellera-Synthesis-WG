# 063 · What was prepared before the block?

## Document references · 17 December 2026

* Scheduling rules Appendix R.6, “First offer and capacity withdrawal,” Core.16(2) and (5), and Core.SyncProtocol SP1–SP3, “First offer after a blocked edge” and the following grant qualification.
* Formal architecture guide §3, “Physical synchronization and direct-input updates,” especially “First offer while blocked,” and “What can continue while P is blocked?”

## Run both builds

After sourcing the kit environment, run `./build.sh && ./sim_sc` here.
Repeat with `./build.sh -D__SYNTHESIS__ && ./sim_sc`. Pass a filename
stem to `./sim_sc` to save a VCD. See the [suite notes](../SCHEDULING_EXAMPLES.md).

## Two tests for a first offer

This extends [example 006](../rules_006_sync_offer/README.md). The filler
enters on 1. On 2 the only pending Push sees a full FIFO while the
reader removes the filler. The restriction from that settled snapshot
still applies in the next preparation window. The peer's valid offer
begins on 2 and is retained until the barrier completes.

| Trial | First prepared sample | Push | Sync | Verdict |
|---|---:|---:|---:|---|
| prepared | 2 | 3 | 3 | Accept prior preparation |
| defer | 4 | 3 | 4 | Accept preparation after release |
| late | 3 | 3 | 3 | Reject new preparation on 3 |
| wait_grant | 2 | 4 | 5 | Accept use of registered retirement |
| guess | 2 | 4 | 3 | Reject fence violation on 3 |

The prepared bit stands for the completed descriptor of the same
pending endpoint. In late it first becomes true in the restricted
window. The two sampled handshakes still match prepared. A checker
that looks only at the releasing snapshot would miss the violation.

In the last two trials an arbiter withholds the grant on 3. The
process-owned Push stays pending behind that complementary gate.
FIFO space alone cannot establish the transfer. In guess the barrier
overlaps anyway. Its physical completion is recorded and the schedule
is rejected. In wait_grant a registered completion authorizes the
later offer. This is one sufficient strategy for the modeled arbiter.

The data gate and FIFO use explicit pins. The peer uses the library
sync operation. In all runs the target word 42 drains on edge 6.
