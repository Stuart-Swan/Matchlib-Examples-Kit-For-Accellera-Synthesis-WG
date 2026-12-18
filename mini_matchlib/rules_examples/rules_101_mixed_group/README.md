# 101 · One stored word and one rendezvous

## Document references · 17 December 2026

* Scheduling rules, B.CT.Joint and B.CT.Compatibility, especially the mixed positive/zero-capacity clause. See also B.CT.Capture and Q.CT.Extension.
* Formal architecture guide §9, the B.CT.Joint row and “What the head proves”.

## Run both builds

After sourcing the kit environment, run `./build.sh && ./sim_sc` here.
Repeat with `./build.sh -D__SYNTHESIS__ && ./sim_sc`. Pass a filename
stem to `./sim_sc` to save a VCD. See the [suite notes](../SCHEDULING_EXAMPLES.md).

## What counts as retirement?

One consumer needs both Pops. A has one FIFO cell and a retained slot. This
one-word experiment never admits a second A. B connects directly to the
consumer's pins. Its producer holds the offer until the handshake. Neither
build gives B a receiving skid. The DUT drives the group explicitly in
both builds, leaving the ordinary producer and result calls to the library.

A arrives on edge 1. On edge 2 its physical read can remove it from the
FIFO. In the standard cases both Pops remain pending until the old slot,
peer request and guard are all present. Only that edge commits the two
Pops and B's matching Push. The inventory check includes the slot.

| Trial | B first offered | Guard opens | Group commits | Result transfers |
|---|---:|---:|---:|---:|
| early | 1 | 1 | 3 | 4 |
| late | 5 | 1 | 5 | 6 |
| guarded | 1 | 6 | 6 | 7 |
| coincident | 1 | 1 | 2 | 3 |

All four return 0x1234. The last trial bypasses the slot. Its physical
read and joint retirement coincide. The monitor must flag this as requiring
an extension, even with a correct payload and indivisible retirement. The
test does not qualify an extension. Compare [070](../rules_070_split_pair/README.md) for an
all-positive group.
