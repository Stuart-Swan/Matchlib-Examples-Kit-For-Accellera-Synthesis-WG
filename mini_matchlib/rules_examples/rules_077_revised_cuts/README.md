# 077 · Revising the comparison from cycle 120 to cycle 100

## Document references · 17 December 2026

* Scheduling rules Appendix L, “Which cuts count” and “Example of a revised set”. See Appendix J, J.CoveringCutSafety[1]–[4], and Appendix L on timeout inferences.
* Formal architecture guide §6, “Covering cuts on the implementation side”, especially “Revising the cuts”. Compare [025 · Covering cuts](../rules_025_covering_cuts/README.md).

## Run both builds

After sourcing the kit environment, run `./build.sh && ./sim_sc` here.
Repeat with `./build.sh -D__SYNTHESIS__ && ./sim_sc`. Pass a filename
stem to `./sim_sc` to save a VCD. See the [suite notes](../SCHEDULING_EXAMPLES.md).

## Fix the claim before searching

D contains the target run's prefixes through edge 100. The test keeps
the empty history and each completed edge, giving 101 checkpoints.
There is at most one retained group on any edge in these runs. Cuts
between transfers consequently have one of the same histories.

The source search examines one candidate through edge 120. Each stream
uses a separate blocking Push process with an always-ready peer in both
builds. Select its endpoint ordinal and byte. There are no strict edges
between the three groups. Source and target are SystemC timing models.

| Run | x = 17 | y = 23 | z = 29 |
|---|---|---|---|
| Source candidate | 80 | 20 | scheduled beyond the run |
| Target | 20 | 80 | 110 |
| Faulty target | 20 | 80, wrong byte 99 | 110 |

The search finds no source history containing z. Record the unsuccessful
comparison at 120. Whether a legal match exists elsewhere remains open.
At 100 the exact source and target histories both contain x and y.
The four ideals of that history cover all 101 checkpoints in D. The
60 x-only checkpoints from 20 through 79 have no exact match among the
searched source prefixes.

The chosen property requires every retained byte to be below 32. Any
restriction keeps the included bytes, so the property is ideal-closed.
The checker also enumerates the restrictions and rejects the corrupted
record from 80 onward. An exact claim at 120 would still require its own
evidence.
