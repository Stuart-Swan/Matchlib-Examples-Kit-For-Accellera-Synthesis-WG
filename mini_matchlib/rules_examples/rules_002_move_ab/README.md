# 002 · Two FIFOs and one outer channel

A word moves from FIFO a to FIFO b. Has the outer channel delivered it yet?

## Document references · 17 December 2026

* Formal architecture guide §2, “Which transfers count toward occupancy?” See “Capacity at two levels” and “Testing the state map.”
* Scheduling rules Appendix J, “Worked template bindings for elaborated locality,” “MoveAB” and the paragraph beginning “For serial staging of outer channel c”.
* Scheduling rules Appendix R.6, “Elaborated accounting” and “State preservation,” and Appendix G, E4.

## Run

After sourcing the kit environment, run `./build.sh && ./sim_sc` here.
Repeat with `./build.sh -D__SYNTHESIS__ && ./sim_sc`.
Pass a filename stem to `./sim_sc` for a VCD. See the [suite notes](../SCHEDULING_EXAMPLES.md).

## Prediction and check

A single physical handshake on `dut1.move` removes a's old head and writes
it to b. Its valid and data come from a, and its ready comes from b.
The two effects are indivisible. An external Push enters a. Only the
handshake at the exit of b is an external Pop. The reader is ready throughout.

| Single-word run | a after edge | b after edge | Pushes minus Pops |
|---|---|---|---|
| 1 · Admit 11 | 11 | empty | 1 |
| 2 · Move 11 | empty | 11 | 1 |
| 3 · Deliver 11 | empty | empty | 0 |

The monitor counts pin transfers, then independently compares the counts to
the FIFO state. Counting only a fails on edge 2. For the single word it
also records three views of the same run. Keeping both transfers in Σ and
hiding delivery at the DUT projection leaves the full Σ log intact. Hiding
delivery in Σ shortens both logs. Both restricted DUT logs show only
admission, and the final physical occupancy is still zero.

Two additional instances offer 22 while 11 moves on edge 2. With depth
one, a starts full and 22 enters on edge 3. With depth two, a admits 22
on edge 2 while 11 moves. The outer count rises to two from the new admission
alone. Both instances deliver 11 and 22 in order on edges 3 and 5.

These checks cover the occupancy, token and visibility examples. The
printed order of independent instances within one edge has no significance.
The reset example is tested separately in [004](../rules_004_blocked_reset/README.md).
