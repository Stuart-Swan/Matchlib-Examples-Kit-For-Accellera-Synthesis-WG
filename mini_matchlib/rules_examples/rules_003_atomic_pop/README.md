# 003 · Two FIFOs, one atomic Pop group

## Document references · 17 December 2026

* Formal architecture guide §9, “Where placement and service can fail,” paragraphs “Two FIFOs, one atomic Pop group” and “What the head proves.”
* Scheduling rules Appendix B, B.CT.Capture (“Coincident atomic member”), B.CT.Guard and B.CT.Joint. See also Q.CT.Groups in Appendix Q and K.CT.JointLemma in Appendix K.

## Run

After sourcing the kit environment, run `./build.sh && ./sim_sc` here.
Repeat with `./build.sh -D__SYNTHESIS__ && ./sim_sc`.
Pass a filename stem to `./sim_sc` for a VCD. See the [suite notes](../SCHEDULING_EXAMPLES.md).

## Prediction and check

The guide specifies the late arrival on b. For this run, a receives 0x12
on edge 1 and b receives 0x34 on edge 5. Both FIFOs have one entry and
no extra capture slot. The shared `pending` bit represents the two
requests at one isolated site. It rises before either arrival.

| Edge | Heads at entry | Guard open throughout | Extra test with guard held until edge 8 |
|---|---|---|---|
| 2–4 | a only | Wait | Wait |
| 5 | a only, b admits 0x34 | Wait | Wait |
| 6 | Both | Read both and retire | Wait |
| 7 | Both in the extra test | Result delivered | Wait |
| 8 | Both in the extra test | Idle | Read both and retire |

In `dut.h`, the ready on each leg requires the other head, the group
request and the guard. The two valid/ready overlaps must agree. Only
the joint edge samples both data fields. Two sequential blocking Pops
would allow a to leave early and change the example.

Both builds use explicit signals at this group. The Policy S option selects
the serial implementation for the ordinary calls around it. The pair
itself is one declared operation. The additional closed-guard run checks
that both words stay available. The monitor checks every read, the pending
bit and the first eligible joint edge. The result channel carries 0x1234
one edge later for inspection. That extra channel is a test fixture.
