# 081 · Two evaluations under one signal binding

## Document references · 17 December 2026

* Scheduling rules Appendix R.6, “Read decisions at an anchor”, Core.5, the continuation test for a sequential Read, and RULE 1.
* Formal architecture guide §5, “Testing a Read decision”, “A branch after a Pop” and “Which observation fits?”. Compare [013 · Conditional Read](../rules_013_conditional_read/README.md).

## Run both builds

After sourcing the kit environment, run `./build.sh && ./sim_sc` here.
Repeat with `./build.sh -D__SYNTHESIS__ && ./sim_sc`. Pass a filename
stem to `./sim_sc` to save a VCD. See the [suite notes](../SCHEDULING_EXAMPLES.md).

## What is known at the anchor?

At the real initial wait on edge 1, z is fixed at 7. The environment
chooses the branch bit after that edge. It arrives by blocking Pop on
edge 4. Both branches finish normally. The only two admitted bit values
are 0 and 1. There is no intervening synchronization or FINISH anchor.

The conditional program evaluates z twice on the true path and skips
both expressions on the false path. Each evaluation has its own site
and local ordinal. The two values are added. The skip path emits the
constant 14 so the byte alone cannot distinguish the cases.

| Program | Evaluations for bit 0 and bit 1 | Decision at the anchor |
|---|---|---|
| Conditional, as in R.6 | 0 and 2 | Binding alone. Selecting this process Read fails RULE 1. |
| Always evaluate twice | 2 and 2 | One logical Read with two uses |
| Always use the constant | 0 and 0 | Absence |

The latter two programs are controls. The decision is made across both
continuations of each program. The observer records each executed site
as its one-based ordinal in the high bits and the bound byte in the low
eight bits. All six results transfer on edge 5 in both builds. No signal
evaluation is inferred from the result or from the number of clock edges.
