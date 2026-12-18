# 025 · What a final history match can cover

## Document references · 17 December 2026

* Scheduling rules Appendix L, “Why the final comparison can miss a target” and “Safety from covering cuts.” See Appendix J, J.CoveringCutSafety [1]–[4], J.IdealPrefixClosed and J.R2CSuccession.
* Formal architecture guide §6, “Covering cuts on the implementation side,” especially “Why the distinction matters,” and “Why the order matters” under “One source execution covering the source domain.” See also §5 “Which ideals survive?”

## Run both builds

After sourcing the kit environment, run `./build.sh && ./sim_sc` here.
Repeat with `./build.sh -D__SYNTHESIS__ && ./sim_sc`. Pass a filename
stem to `./sim_sc` to save a VCD. See the [suite notes](../SCHEDULING_EXAMPLES.md).

## Two independent output groups

Two processes write one byte each to distinct initially empty FIFOs.
There is no required ordering path between the output groups. The
comparison records each endpoint's one occurrence and value. Its
history omits raw timing. Fix the source and target runs before the
comparison and retain the empty cut and completed edges 1–5 of each.

| Edges | Target | Source |
|---|---|---|
| 0–1 | Empty | Empty |
| 2–3 | x = 17 | y = 23 |
| 4–5 | x = 17 and y = 23 | x = 17 and y = 23 |

The final histories match. The two target cuts containing only x have
no exact match among these source cuts. They are still whole-group,
down-closed subsets of the final history. With no required edge between
x and y, all four subsets retain the induced order and all included
records. A separate corrupted trial changes x to 99 and must fail
the final comparison despite the same endpoint set.

The checker evaluates two properties on the source cuts and checks
closure by enumerating subsets of the observed target and source
histories. Requiring each byte to be below 32 survives restriction.
Requiring y whenever x is present holds at every source cut in the table
and at the matched final history. It fails on the target's x-only cuts.
The missing match is specific to the chosen source run.

## A separate observation with a required edge

For the second guide example use the target run, retain x, omit y and
observe the settled output of the independent combinational component C.
Its register changes after edge 2. The initial sample 5 on 1 and changed
sample 7 on 3 produce emissions u1 and u2. The repeated samples produce
no new emission. Here x occurs between u1 and u2.

The property requires x if u1 precedes u2 in the induced required order.
The intentionally incomplete graph omits succession. All eight subsets
are ideals and none has the ordered pair. With the required u1-before-u2
edge, six ideals remain. Exactly one violates the property, {u1,u2}.
That subset is never a prefix of this target run. Checking the full
history alone would miss it.

The examples test finite instances of these obligations. No generated
RTL or general reachability or closure proof is assumed.
