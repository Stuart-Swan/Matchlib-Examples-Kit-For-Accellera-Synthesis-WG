# 104 · When a miss controls the next poll

## Document references · 17 December 2026

* Scheduling rules, Core.RegSeq, Core.NBDecision and Appendix L.4, “Unsupported behavior”.
* Formal architecture guide §3, later-Horizon use of returned status, and §10, decision agreement and failed polls.

## Run both builds

After sourcing the kit environment, run `./build.sh && ./sim_sc` here.
Repeat with `./build.sh -D__SYNTHESIS__ && ./sim_sc`. Pass a filename
stem to `./sim_sc` to save a VCD. See the [suite notes](../SCHEDULING_EXAMPLES.md).

## A-priority selection under three contracts

The fast control tries A and issues B immediately on a miss. Its two
poll records share a Horizon. The registered design tries B only on the
following edge. The atomic design has one fixed selection site and one
decision over the A and B offers. No A status is returned to a sequential
caller inside that choice. The input sources hold valid independently of
ready. The output reports the winning byte, or zero, one edge later.

| Offers | Fast cascade | Registered fallback | Atomic choice |
|---|---|---|---|
| B from edge 1 | B on 1 | B on 2 | B on 1 |
| B from edge 2 | miss on 1 | B on 2 | miss on 1 |
| Both from edge 1 | A on 1 | A on 1 | A on 1 |
| Neither | miss on 1 | miss on 2 | miss on 1 |

The test checks the decision records and the transfer pins separately.
The fast control exhibits a prohibited same-Horizon dependency on all
three A-miss paths, including the one with no transfer. The A-hit path
does not exercise that dependency. The control as a whole fails on this
domain. Matching its pins by replay cannot repair it. The atomic model
changes the declared decision structure. It is an explicit alternative
design and would need its own qualification.

The pin logic fixes these decision Horizons in both builds. It models
the effect of a dependent cascade without assuming any particular wait
inside the library's PopNB implementation. See [100](../rules_100_nb_windows/README.md)
for ordinary API calls, input prefetch and timing.
