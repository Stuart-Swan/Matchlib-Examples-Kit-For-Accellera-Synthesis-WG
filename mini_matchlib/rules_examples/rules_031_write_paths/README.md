# 031 · One signal Write with two possible successor waits

## Document references · 17 December 2026

* Scheduling rules, “Avoiding Pre-HLS and Post-HLS Simulation Mismatches,” RULE 1, “A Write with two possible successors” and “Rewrite using one successor site per Write.” See R2/E2.
* Formal architecture guide §5, “Which synchronization anchors a signal Write?” and “WAIT 1, 2 and 3.”

## Run both builds

After sourcing the kit environment, run `./build.sh && ./sim_sc` here.
Repeat with `./build.sh -D__SYNTHESIS__ && ./sim_sc`. Pass a filename
stem to `./sim_sc` to save a VCD. See the [suite notes](../SCHEDULING_EXAMPLES.md).

## Follow the Write through both paths

Each clocked writer starts with some_value = 21 and o1 = 0. It samples
go at WAIT 1. On the true path the local function adds 10. On the false
path the writer takes WAIT 2. Both paths end at WAIT 3. The second local
function leaves the tracked state unchanged. The two trials each execute
both branches in opposite orders.

| Trial | Wait sites on edges 1–5 | Edges carrying Writes | Receiver samples of o1 |
|---|---|---|---|
| true_false | 1, 3, 1, 2, 3 | 2 and 4 | 0, 21, 21, 31, 31 |
| false_true | 1, 2, 3, 1, 3 | 2 and 5 | 0, 21, 21, 21, 21 |

Compare the single source assignment before the branch with the two
branch-local assignments. The true path must present the original value
even though the local variable has already changed. The false path must
present it at WAIT 2 exactly once. The monitor samples the settled signal
and the assignment strobe at the wait edge. The strobe distinguishes a
repeated assignment of 21 from a cycle in which the wire merely holds 21.

## Two incorrect placements

Moving the Write to just before WAIT 3 changes the true-path value and
misses WAIT 2 on the false path. When true runs first, the wrong value
persists through the next WAIT 1. Repeating an already completed Write
at WAIT 3 on the false path changes only the occurrence count. The
checker compares the exact discrepancy edges for each faulty version.

The source statement has two feasible successor sites. The rewrite gives
each statement one site. These are signal-only SystemC simulations in
both builds. They do not decide whether an HLS tool can discharge the
exception for the original statement.
