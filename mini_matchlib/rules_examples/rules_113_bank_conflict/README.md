# 113 · Two atomic reads competing for one bank

## Document references · 17 December 2026

* Scheduling rules, B.CT.Joint, B.CT.Guard joint form, K.CT.Guard and K.CT.JointLemma. See Core.TransferLaw on physical commitment.
* Formal architecture guide §9, KP7 and “What the head proves”, and §3 on handshake coherence. This supplemental test extends [084](../rules_084_joint_windows/README.md) with an explicit bank allocation.

## Run both builds

After sourcing the kit environment, run `./build.sh && ./sim_sc` here.
Repeat with `./build.sh -D__SYNTHESIS__ && ./sim_sc`. Pass a filename
stem to `./sim_sc` to save a VCD. See the [suite notes](../SCHEDULING_EXAMPLES.md).

## Can both addresses be served together?

Two independent senders hold their index offers. The paired design
requires both inputs to retire atomically and both lookups on that
edge. Even and odd addresses use different banks. Each bank has one
read port except in the dual-port trial. A lookup is indivisible here.
No speculative read or staging register is available.

| Trial | Addresses | A and B acceptance edges | Sum | Check |
|---|---|---|---:|---|
| left | 2 only | 1, – | 5 | A feasible |
| right | 6 only | –, 1 | 17 | B feasible |
| conflict | 2 and 6 | –, – | – | two reads need the same single port |
| dual | 2 and 6 | 1, 1 | 22 | two ports suffice |
| separate | 2 and 3 | 1, 1 | 12 | one port on each bank |
| delayed | 2 and 3 | 4, 4 | 12 | bank 0 occupied through 3 |
| split | 2 and 6 | 1, 2 | 22 | reject partial retirement |
| over | 2 and 6 | 1, 1 | 22 | reject overbooking |

The conflict trial has two individually feasible requests on all nine
samples. Its fixed address mapping prevents simultaneous allocation on
every continuation without reset or a resource change. Individual service
cannot resolve it. There is no eligible joint handshake to defer.

The checker counts accesses per bank independently of the grant logic
and compares both acceptance edges. The last two faulty schedules return
the correct arithmetic result. The test explicitly drives the group's
ready signals in both builds. It models bank demand with a lookup table
and checks resource use in simulation. It does not infer a RAM layout
from synthesis.
