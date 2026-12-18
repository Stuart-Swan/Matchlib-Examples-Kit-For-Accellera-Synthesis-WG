# 047 · Projection and rebinding at the same transfer

## Document references · 17 December 2026

* Scheduling rules Core.RegisteredR2CBatch, ERB2 “Binding and projection,” Appendix J, J.R2CEdgeSample and J.R2CSuccession, and Appendix S.3, “Exact-prefix checks.”
* Formal architecture guide §5, “Projection and rebinding” and “One execution, two observation slices.”

## Run both builds

After sourcing the kit environment, run `./build.sh && ./sim_sc` here.
Repeat with `./build.sh -D__SYNTHESIS__ && ./sim_sc`. Pass a filename
stem to `./sim_sc` to save a VCD. See the [suite notes](../SCHEDULING_EXAMPLES.md).

## One run, two histories

Use the guide's first two register pairs and append (6,5) as a third
sample. C observes the complete pair (z,p) consisting of the eight-bit
sum and its low bit. An independent producer sends 73 on edge 1. Its
transfer T is the only independent unit before close. The consumer saves
each old sum before the next registers become visible.

Assume the claim allows either binding. B selects T. B′ omits T even as
proof support. Both use the same frozen pair and the same ordinary trigger.
The monitor records whole units with their edge, step, ordinal and value.
It projects B by copying just C's records, including their original steps.

| Cut | Projected B | B′ |
|---|---|---|
| SettlePoint on 1 | Empty | Empty |
| Immediately after T | (3,1) | Empty |
| Next origin | (3,1) | (3,1) |
| After edge 2 | Append (9,1) | Append (9,1) |
| After edge 3 | Append (11,1) | Append (11,1) |

The origin comparison checks values and ordinals. The monitor separately
checks the first completion step in each log. The VCD fields
`projected_at_T` and `rebound_at_T` keep the two counts at the transfer.

A second projection hides just C2 from the three-emission sequence. Close
the required order before erasing. The remaining ideals are the empty
set, {C1} and {C1,C3}. The path through C2 still excludes {C3} alone.
