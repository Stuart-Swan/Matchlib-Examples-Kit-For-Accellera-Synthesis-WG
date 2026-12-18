# 014 · Two Writes, a stalled message and a paired anchor

## Document references · 17 December 2026

* Scheduling rules Appendix J, “Example J.AnchorBatchPair (symbolic local discharge with changing inputs and message stalls).” See J.AnchorInventory, Core.SyncProtocol SP3 and SP5, and R2/E2.
* Formal architecture guide §5, “Which synchronization anchors a signal Write?” and the paragraph beginning “For a single writer.”

## Run both builds

After sourcing the kit environment, run `./build.sh && ./sim_sc` here.
Repeat with `./build.sh -D__SYNTHESIS__ && ./sim_sc`. Pass a filename
stem to `./sim_sc` to save a VCD. See the [suite notes](../SCHEDULING_EXAMPLES.md).

## Distinguish the pending Write from the retained signal

At the first unary wait Q sees link = 99. P captures input v and cfg = 3.
The ordinary input changes to 50 immediately afterward. The old operands
give y = (v + 3) modulo 256. P writes y+1 and then y to the pending
value and offers y on rendezvous c. Both Writes have g as their next
synchronization. Only the final value supplies the drive at g.

The rendezvous uses explicit ready, valid and data pins. Both endpoints
wait for the same transfer. That keeps c unbuffered in both builds.
P then asserts sync ready. Q supplies valid immediately or after a delay.
The external configuration pins change to 7 with this valid offer after
ready has been established, or on the same settled sample as ready.
All old uses rely on the captured operands.

| Trial | Initial v | y | Transfer c | Paired g | Unary h |
|---|---:|---:|---:|---:|---:|
| fast | 5 | 8 | 2 | 3 | 4 |
| stalled | 5 | 8 | 5 | 8 | 9 |
| wrap | 254 | 1 | 4 | 6 | 7 |

## Check both sides of the committing edge

For the stalled trial the console shows pending, retained and settled
link values of 8/99/99 before g and 8/99/8 on g. A combinational method
establishes the final drive independently of Q's sample. This lets Q
read 8 on the committing edge even though the retained register updates
only afterward. P reads the new cfg value 7 at that same anchor. Q
reads 8 again at h with no further Write.

The monitor checks the initial sample, request persistence, the message,
the pending value, the pre-edge drive and the registered results
separately. The chosen stalls and values instantiate three members of
the symbolic family. The example takes g after c in all three trials.
