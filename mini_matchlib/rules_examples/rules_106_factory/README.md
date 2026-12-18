# 106 · The chair factory, minute by minute

## Document references · 17 December 2026

* Scheduling rules, Appendix A, “Factory Analogy”, the four timetables for seats and backs and the timing convention immediately before them. See also E3 and E4.
* Formal architecture guide §2, “Three kinds of order”, and §3 on same-cycle rendezvous. Compare [094](../rules_094_issue_reversal/README.md) for crossed directions.

## Run both builds

After sourcing the kit environment, run `./build.sh && ./sim_sc` here.
Repeat with `./build.sh -D__SYNTHESIS__ && ./sim_sc`. Pass a filename
stem to `./sim_sc` to save a VCD. See the [suite notes](../SCHEDULING_EXAMPLES.md).

## Reproduce the timetables

Person 1 sends parts for two chairs. Person 2 receives each part. A
parallel sender launches both calls together and waits for both before
starting the next chair. These independent rendezvous can finish on
different edges. An atomic pair would give a different mixed trial.

Minute 1 begins on the suite's edge 0. As in Appendix A, the Push column
dates a call in the execution following an edge. The Pop column dates
the return at an edge. A newly launched offer can first transfer one
minute later. The monitor samples on both sides of each edge.

| Sender / receiver | Seat calls | Back calls | Seat returns | Back returns |
|---|---|---|---|---|
| Serial / serial | 1, 3 | 2, 4 | 2, 4 | 3, 5 |
| Parallel / parallel | 1, 2 | 1, 2 | 2, 3 | 2, 3 |
| Parallel / serial | 1, 3 | 1, 3 | 2, 4 | 3, 5 |
| Serial / reversed | 1 | none | none | none |

In the last row the first seat offer waits for seat ready. The receiver
waits for the first back, which can only be launched after that seat
transfers. Neither process has another transition that can release the
wait. The seven sampled minutes check this invariant. The hypothetical
minute-2 and minute-3 completions in the document must never appear.

Both builds drive the Matchlib pins explicitly to keep zero storage and
the four chosen schedules. The parallel trials model schedule choices
directly, independently of the library's serial call implementation.
