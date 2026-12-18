# 028 · Checking split memory effects on unfinished prefixes

## Document references · 17 December 2026

* Scheduling rules Appendix R.6, “Memory fences on open prefixes” and “Following accesses and transformations.” See Core.MemSyncOrder, especially “Representation,” “Access before s” and “Access after s.”
* Formal architecture guide §5, “Memory mapping,” “Memory fences on unfinished prefixes,” “A store before the fence” and “A load after the fence.”

## Run both builds

After sourcing the kit environment, run `./build.sh && ./sim_sc` here.
Repeat with `./build.sh -D__SYNTHESIS__ && ./sim_sc`. Pass a filename
stem to `./sim_sc` to save a VCD. See the [suite notes](../SCHEDULING_EXAMPLES.md).

## The declared mapping

One private RAM word starts at 0x1234. The logical store commits with
its low byte on edge 4. Its mapping requires both bytes, low 0xb2 and
high 0xa1. The high byte may arrive separately. The following load
has two lane commits. Its first commit already needs a completed fence.
The trace letters l, h, r and R denote low write, high write, low read
and high read. A dash is idle. The request packs opcode and byte into
a mini_matchlib message. The RAM retires one accepted request per edge.

The source path and required effects are declared separately from the
implemented transactions. The logical memory observer need not include
the sync in its output. The audit still samples the actual paired
handshake, including on paths with only a following access.

## What should happen

| Instance | Expected fence verdict |
|---|---|
| pending, open_part | The owner offers s on edge 5 and waits through 9. Neither the full store nor the partial one has missed a deadline. |
| tie | The final high byte and the sync both commit on 5. Accept. |
| missing, late | Reject at the close of 5. In late the high byte on 6 produces the same RAM value as tie. |
| copy | A diagnostic copy (c) on 6 is allowed. It reads the completed high byte into a dedicated mirror with no path back into RAM or the load. |
| load_pending, load_tie | The first load part on 5 fails immediately. The sync completes on 7 or 5, respectively. |
| load_after | A sync on 5 permits the load on 6 and 7. The result is 0x1234. |
| merged | One physical operation (m) writes and forwards the high byte across s. Reject this shared representation. |

The copy and late operations use the same internal bus. Only the late
write supplies a required part of the store. Hiding that bus could
never justify dropping the high byte.

## Two views of one simulation

The finer monitor takes the sync at the sampling edge, checks that the
prefix is still open and accounts for the RAM update before cycle
close. The whole-edge monitor collects the accepted transaction and
the sync together, visiting the transaction first. The first failure
must agree after every cycle. A failure remains recorded after later
traffic. The explicit bus pins in both builds eliminate extra port
storage at this memory boundary.

This checks the scheduling rule for a declared one-word mapping.
It does not qualify a cache, establish Core.MemFaithful or exercise
cross-process shared-memory lowering.
