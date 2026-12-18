# 006 · The last blocking Push and a paired synchronization

## Document references · 17 December 2026

* Scheduling rules, formal core, Core.SyncProtocol, “Retained same-edge synchronization offer” through “First offer after a blocked edge.” See also Core.16(5), Core.SyncFenceOrder and Appendix G, E5.
* Formal architecture guide §3, “Physical synchronization and direct-input updates,” especially “A same-edge offer,” “Retaining the offer” and “First offer while blocked.”

## Run both builds

After sourcing the kit environment, run `./build.sh && ./sim_sc` here.
Repeat with `./build.sh -D__SYNTHESIS__ && ./sim_sc`. Pass a filename
stem to `./sim_sc` to save a VCD. See the [suite notes](../SCHEDULING_EXAMPLES.md).

## What can complete together?

The paired synchronization is already prepared independently of the Push.
It has no configuration pins. The Push of 0x22 is its last outstanding
message prerequisite. The FIFO has one slot, no bypass, no additional
credit check and no late grant. Its ready is the old-space test.

The DUT computes `will_push = target && valid && ready`. The first
synchronization offer uses only that request and the old FIFO state.
Once offered, ready stays high until the peer accepts. The peer uses
mini_matchlib's `sync_write()` and holds valid until the transaction commits.

| Trial | Setup | Target Push | Sync commit |
|---|---|---:|---:|
| empty | Space and peer both available | 2 | 2 |
| full | Filler 0x11 enters on 1 and leaves on 2 | 3 | 3 |
| late | Peer first offers valid on 5 | 2 | 5 |

In the full case the Pop on edge 2 cannot authorize admission on that same
edge. Both actions of interest can complete on edge 3. In the late case
the Push completes even though the peer has yet to offer valid. The held
bit keeps ready asserted through edge 5 without sending another word.

The monitor checks the two sampled handshakes independently, then accounts
for a coincident Push before testing the synchronization fence. E5 permits
equal clock numbers. The required predecessor still matters. The example
models the prepared offer directly at the pins in both builds. It does not
infer that an ordinary sequential call to sync after a returning push
automatically has this timing.
