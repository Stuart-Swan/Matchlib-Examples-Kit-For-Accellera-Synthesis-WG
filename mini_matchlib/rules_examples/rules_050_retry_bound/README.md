# 050 · One failed poll per cycle and the B4 count

## Document references · 17 December 2026

* Scheduling rules Normative Formal Core, B4 “Uniform source stutter bound (FPD),” Appendix R.6, “Source progress,” and Core.NBDecision and E5.
* Formal architecture guide §3, “What B4 counts,” “One failed poll per cycle,” “Waits selected into S” and “Waits omitted from S.”

## Run both builds

After sourcing the kit environment, run `./build.sh && ./sim_sc` here.
Repeat with `./build.sh -D__SYNTHESIS__ && ./sim_sc`. Pass a filename
stem to `./sim_sc` to save a VCD. See the [suite notes](../SCHEDULING_EXAMPLES.md).

## Replay one execution

The caller makes one unsuccessful PopNB attempt per interval. An
explicit clocked controller drives ready at the empty link in both builds.
It records the decision and completes the prepared unary wait at the
same edge. The next attempt belongs to the next edge. An owner tag makes
the change visible even though ready stays high. The clock alone lets
the caller retry. There is no stable wait or affecting reset.

A second process sends 1, 2 and 3 on edges 2, 5 and 8. No transfer belongs
to the polling process. The owner, decision and completion tags are
instrumentation. There are no selected signal anchors or blocking
predecessors in this loop. Each attribution and release check is shared
by all three views.

| View after 8 attempts | Proof waits | Outer waits | Most failed decisions in one stretch |
|---|---:|---:|---:|
| Select each wait | 8 | 8 | 1 |
| Omit waits from S | 0 | 0 | 8 |
| Select each wait, then project it away | 8 | 0 | 1 |

Each failed decision counts once, including on the three peer edges.
The monitor checks every prefix through attempt 8. Omission leaves
the operational interval boundary intact. Projection leaves the B4
stretch boundary intact as well.

These numbers count only the failed-decision contribution. The full B4
count includes other executed ε steps such as evaluation and issue.
The omitted-wait observation already needs at least eight steps for
this prefix. The simulation establishes no uniform bound, fairness
guarantee or eventual service.
