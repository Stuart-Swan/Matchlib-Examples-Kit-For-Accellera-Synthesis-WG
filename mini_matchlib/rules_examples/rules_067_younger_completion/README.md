# 067 · Younger completion during an older block

## Document references · 17 December 2026

* Scheduling rules, Core.14–16, especially Core.16(3) and Core.16(5), “drainage and pre-issued completion” and “Preservation of stalled work”. See also R.6, “Blocked-frontier audit”.
* Formal architecture guide §3, “What can continue while P is blocked?”, first two paragraphs.

## Run both builds

After sourcing the kit environment, run `./build.sh && ./sim_sc` here.
Repeat with `./build.sh -D__SYNTHESIS__ && ./sim_sc`. Pass a filename
stem to `./sim_sc` to save a VCD. See the [suite notes](../SCHEDULING_EXAMPLES.md).

## Experiment

A and B are independent blocking Pushes on separate unbuffered links.
The explicit controller issues A, then B, before the first settled snapshot
in both builds. These are scheduled requests, so the build flag does
not serialize them. A is first in source order. Its stalled work owns
operand 40 with writer tag 1, needed later for an addition.

B must transfer on edge 3 while A remains disabled. The active restriction
survives that transfer. A holds 11 through its commit on edge 5. The
next L1 window can use the saved operand and issue the report for edge 6.
The checker samples the live state after the joint update and checks
the actual operand and writer consumed at the later evaluation.

| Storage on B completion | First violation | Operand and writer used | Report |
|---|---|---|---|
| Separate register | none | 40 from 1 | 42 |
| Clobber live value | 3 | 41 from 1 | 43 |
| Reassign equal data | 3 | 40 from 2 | 42 |

The last two runs are deliberately faulty storage allocations. A check
of transferred bytes alone would accept the last one. All three must
finish, and the two faults must be detected exactly at the update.
