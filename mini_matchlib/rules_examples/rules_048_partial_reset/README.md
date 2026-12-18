# 048 · An ending emission during partial reset

## Document references · 17 December 2026

* Scheduling rules Appendix S.3, “Positive ERB2 cases” and “Partial reset.” See Core.RegisteredR2CBatch, G.R2CResetLedger, RW4 and J.R2CSuccession.
* Formal architecture guide §5, “R2C signals from one settled snapshot” and “Partial reset.”

## Run both builds

After sourcing the kit environment, run `./build.sh && ./sim_sc` here.
Repeat with `./build.sh -D__SYNTHESIS__ && ./sim_sc`. Pass a filename
stem to `./sim_sc` to save a VCD. See the [suite notes](../SCHEDULING_EXAMPLES.md).

## Two observation owners

A and B each own a combinational Write. The first local reset assertion
is the retained RESET of A at edge 2. Both islands participate in the
ending snapshot. A is inactive on the held edge 3 and participates as
soon as reset is released on 4. B continues on every edge. Both use
ordinary observation without fresh requests.

| Edge | A value | B value | A ordinal after edge | B ordinal after edge | Event |
|---|---:|---:|---:|---:|---|
| 1 | 1 | 3 | 1 | 1 | First observations |
| 2 | 5 | 9 | 2 | 2 | A2, B2 and RESET on one step |
| 3 | 5 | 9 | 2 | 2 | A held, B stutters |
| 4 | 5 | 9 | 3 | 2 | A restarts with the repeated 5 |
| 5 | 5 | 11 | 3 | 3 | Only B changes |

The checker uses the rising assertion as the first qualifying step on
edge 2. It records A2 under the original epoch, then clears A's comparison
state while preserving its ordinal. The next record carries reset key 2.
B retains its new comparison value throughout the hold. A separate
physical check sums B's five samples and transfers 41 on edge 6.

On the four groups A2, RESET, A3 and B2 the required order contains
A2 before RESET before A3, plus direct A succession. B2 is independent.
The monitor enumerates eight ideals. Keeping just RESET and B2 permits
both singletons. Keeping just A2 and A3 excludes the singleton A3.
