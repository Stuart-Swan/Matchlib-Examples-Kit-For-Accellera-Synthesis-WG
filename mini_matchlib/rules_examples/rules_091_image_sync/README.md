# 091 · A new configuration for each image

## Document references · 17 December 2026

* Scheduling rules, “Direct Inputs”, the two-dimensional image loop labeled Catapult Matchlib example 61 and its sync update protocol. See Core.SyncProtocol, Core.16(7) and the CO2–CO4 configuration rules.
* Formal architecture guide §3, “Updating a direct input” and the paragraph on protecting old uses, §5, “Direct inputs and retained values”, and §11 BF3.

## Run both builds

After sourcing the kit environment, run `./build.sh && ./sim_sc` here.
Repeat with `./build.sh -D__SYNTHESIS__ && ./sim_sc`. Pass a filename
stem to `./sim_sc` to save a VCD. See the [suite notes](../SCHEDULING_EXAMPLES.md).

## What changes at the frame boundary?

The environment waits to see sync ready. It presents the five new fields
together with valid for the following edge. The DUT calls the library sync
operation at the start of every image, including an empty one. Bounds,
weights and threshold are used directly inside the loop. The test holds
the vector until the next authorized update.

This reduced version uses two eight-bit input lanes. A pixel is an explicit
atomic pair. Both ready pins remain low throughout each barrier, including
the committing edge, even when a future pixel is already offered. All old
output transfers finish before the DUT offers the next sync. The arithmetic
uses integer square root, rounded down, and a strict greater-than test.

| Rows × columns | Weights | Threshold | Input pairs | Roots | Outputs |
|---|---|---:|---|---|---|
| 1 × 3 | 1, 4 | 5 | (9,4), (12,7), (1,2) | 5, 6, 3 | 6 |
| 0 × 2 | 9, 9 | 0 | None | None | None |
| 2 × 1 | 4, 1 | 4 | (9,4), (16,0) | 6, 8 | 6, 8 |

The repeated pair (9,4) is filtered in the first image and accepted in
the third. One non-square sum, 40, checks rounding. A value equal to the
threshold must be omitted.

| Sink | Sync commits | Pixel transfers | Output transfers |
|---|---|---|---|
| Ready | 2, 8, 10 | 3, 4, 6, 11, 13 | 5, 12, 14 |
| Held through 6 | 2, 10, 12 | 3, 4, 8, 13, 15 | 7, 14, 16 |

Both builds use the same explicit pixel and result pins. This finite
test checks the protocol and computations. The controller serializes
work on a blocked result and makes no pipelined throughput claim.
