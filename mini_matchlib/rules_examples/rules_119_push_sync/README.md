# 119 · A blocking Push followed immediately by sync

## Document references · 17 December 2026

* Scheduling rules, Core.SyncProtocol SP1–SP3, Core.SyncFenceOrder, E5 and Appendix H §3. In particular, SP3 distinguishes process-facing completion from later external delivery.
* Formal architecture guide §3, the buffered Push example before “Physical synchronization and direct-input updates”. Compare [006](../rules_006_sync_offer/README.md) and [115](../rules_115_pushnb_models/README.md).

## Run both builds

After sourcing the kit environment, run `./build.sh && ./sim_sc` here.
Repeat with `./build.sh -D__SYNTHESIS__ && ./sim_sc`. Pass a filename
stem to `./sim_sc` to save a VCD. See the [suite notes](../SCHEDULING_EXAMPLES.md).

## Which event is the predecessor?

The native thread calls blocking Push(49), a paired sync and then
Push(82) on another channel. The first recipient drives ready explicitly,
so there is no automatic receiver skid. The physical control explicitly
waits for the first handshake. The buffered trial inserts a one-cell
FIFO with no fall-through. The program and pin schedules are fixed.

Each entry below gives the **Push return / first admission / sync
commit / final delivery** edges. Edge 0 is the initial launch.

| Trial | Default | Policy S |
|---|---|---|
| immediate | 0 / 1 / 1 / 1 | 1 / 1 / 2 / 1 |
| slow | 0 / 6 / 1 / 6 | 6 / 6 / 7 / 6 |
| late_peer | 0 / 6 / 8 / 6 | 6 / 6 / 8 / 6 |
| buffered | 0 / 1 / 1 / 6 | 1 / 1 / 2 / 6 |
| physical | 6 / 6 / 7 / 6 | 6 / 6 / 7 / 6 |

The checker tests a **candidate binding** that assigns the first Push
commit to the front handshake. An admission on the sync edge satisfies
this timing bound. In buffered, admission is into the FIFO. That word
survives the sync and reaches the sink on edge 6. Every trial also
checks the next call's transfer one edge after sync.

In slow under DIRECT_PORT the sync completes while the output offer
is still pending. The candidate binding fails. In late_peer the actual
order passes, but the same early offer would allow an illegal response
in a domain permitting a peer on edge 1. The flag offer_risk tests that
larger domain. No sampled handshake is suppressed by the checker.

This experiment concerns the declared boundary. An alternative that
accounts for the earlier pending output at another commitment point
needs an explicit storage, request and ordering justification. The
result alone establishes no violation by a synthesized implementation.
