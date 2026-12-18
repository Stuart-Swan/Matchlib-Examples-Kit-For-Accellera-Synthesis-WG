# 011 · When can the next Push start?

## Document references · 17 December 2026

* Scheduling rules, Core.14–15 and Core.16(1)–(3), especially “Persistence and release,” “Identity of one activation” and “Example of release timing.” See Core.16(5) for previously issued work.
* Formal architecture guide §3, “When can P launch later work?” and “Applying the rule to RTL.”

## Run both builds

After sourcing the kit environment, run `./build.sh && ./sim_sc` here.
Repeat with `./build.sh -D__SYNTHESIS__ && ./sim_sc`. Pass a filename
stem to `./sim_sc` to save a VCD. See the [suite notes](../SCHEDULING_EXAMPLES.md).

## Map the guide's t to edge 2

The producer makes three blocking calls on the same port. Their distinct
payloads identify the request owner. Word 1 fills a depth-one FIFO. Word
2 is the blocked target. Word 3 is the next call. There is one blocking
frontier member at a time at this boundary. The reader first drains word
1 on edge 3. The guide's four rows then give the following prediction.

| Edge | Inherited restriction in L1 | Settled pins and effect |
|---|---|---|
| 2 | No | Word 2 sees a full FIFO. The activation starts. |
| 3 | Yes | Word 2 still sees a full FIFO. The reader takes word 1. |
| 4 | Yes | Word 2 commits. The snapshot releases the restriction. |
| 5 | No | Word 3 appears and sees a full FIFO. A new activation starts. |

On 5 the reader takes word 2. Word 3 commits on 6 and drains on 7.
Valid stays high through both owner changes. The monitor checks the old
payload and old space on every edge. Its activation record preserves the
original start through every blocked sample. L1 of the releasing edge
still belongs to the restriction. The second trial delays the first Pop
until edge 5. The first activation then lasts through edge 5, the target
commits on 6 and the successor first appears on 7.

## What the two builds measure

In Policy S the third call is reached after the second Push completes.
In DIRECT_PORT the output buffer accepts word 2 before its FIFO admission.
The producer has already reached call 3 by the first blocked snapshot.
No new call is reached during the inherited restriction in either run.

The console shows both the last C++ call reached and the count of returns.
The checker separately decodes the first sampled offer for each word on
the FIFO pins. A C++ call return alone cannot locate this handshake.
The activation record is reconstructed by the testbench. It does not
drive the producer. These trials exercise one repeated endpoint without
reset or additional frontier members.
