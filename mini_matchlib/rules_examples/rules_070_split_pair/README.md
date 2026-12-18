# 070 · Split capture before an atomic pair retires

## Document references · 17 December 2026

* Scheduling rules, B.CT.FIFO, B.CT.Capture (“Split capture” and “If both forms are permitted”), B.CT.Guard, B.CT.Joint and Core.TransferLaw.
* Formal architecture guide §9, “Two FIFOs, one atomic Pop group” and “If a has a capture slot”. Compare [003 · Atomic Pop](../rules_003_atomic_pop/README.md) for the same late arrival without a capture slot.

## Run both builds

After sourcing the kit environment, run `./build.sh && ./sim_sc` here.
Repeat with `./build.sh -D__SYNTHESIS__ && ./sim_sc`. Pass a filename
stem to `./sim_sc` to save a VCD. See the [suite notes](../SCHEDULING_EXAMPLES.md).

## Which event frees the credit?

An isolated pair owns both Pop requests. Each input has a depth-one
queue. A also has a dedicated capture slot and one outstanding-item
credit. Both forms are allowed for A. With both resources and the
guard, the controller retires the pair immediately. Otherwise it reads
an available A head into the empty slot. B has no capture slot.

The explicit ready/valid logic permits one A read. A held word prevents
another read. The shared pending bit clears only at joint retirement.
A second Push of 0x56 follows the initial 0x12 and probes the credit.
B supplies 0x34. The checker counts A Pushes minus retired pairs and
compares that count with queue plus slot occupancy after every edge.

| Trial | B enters | A captured | Pair retires | Second A enters | First violation |
|---|---|---|---|---|---|
| late | 5 | 2 | 6 | 7 | none |
| coincident | 1 | none | 2 | 3 | none |
| guarded | 1 | 2 | 5 | 6 | none |
| early | 5 | 2 | 6 | 3 | 3 |

In the guarded trial the joint guard first opens on edge 5. In the
early-credit control the producer sees free queue space while the slot
still holds a word. This violates the declared credit of one. All runs
deliver 0x1234 one edge after retirement and leave 0x56 in the queue.
The controller uses explicit pins for the group and ordinary Push and
Pop calls around it in both builds. This split realization lies outside
the plain-FIFO lazy case in guide §8.
