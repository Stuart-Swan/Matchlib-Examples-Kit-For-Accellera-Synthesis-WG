# 068 · When a private result survives in the hardware

## Document references · 17 December 2026

* Scheduling rules, Core.16, “Abstractly invisible physical computation”, “Observation obligation for private computation” and “Legal later use and persisting activations”. See also RBP1 and the R.6 blocked-frontier audit.
* Formal architecture guide §3, “What can continue while P is blocked?”, the private FIFO-head candidate and the affecting RESET.

## Run both builds

After sourcing the kit environment, run `./build.sh && ./sim_sc` here.
Repeat with `./build.sh -D__SYNTHESIS__ && ./sim_sc`. Pass a filename
stem to `./sim_sc` to save a VCD. See the [suite notes](../SCHEDULING_EXAMPLES.md).

## Binding and prediction

A single writer sends one word per epoch. The epoch label therefore
identifies its occurrence here. The consumer computes 2x + 1. It may
privately inspect the FIFO head on edge 3 without requesting a Pop.
The test compares all three buses, occupancy and source milestones
against a trial with no peek. The chosen external observations exclude
the private registers. Those registers are traced for the checker.

The first Push commits on edge 2. Where specified, RESET on edge 4
affects producer, queue, reader and sink together. It clears occupancy
and validity. The retained bits still say 19 from writer 1. A new Push
on edge 6 establishes writer 2. Every trial performs its only Pop on
edge 7, uses the returned operand on edge 8 and reports on edge 9.

| Trial | Pop word | Use on edge 8 | Report | First violation |
|---|---|---|---|---|
| plain | 9 | compute | 19 | none |
| reuse | 9 | valid candidate | 19 | none |
| reset | 9 | recompute after reset | 19 | none |
| stale | 9 | match by bits alone | 19 | 8 |
| different | 12 | recompute after reset | 25 | none |

The reset and stale trials must agree on all sampled pins. The writer
audit independently reconstructs the required identity from actual
admissions and rejects stale reuse. The test uses explicit pins in
both builds so the separate reset islands have no extra input storage.
It tests this observation choice and a single writer per epoch.
