# 005 · A non-blocking arbiter remembers an earlier poll

## Document references · 17 December 2026

* Scheduling rules Appendix L, “Worked examples” → “A non-blocking arbiter remembers an earlier poll.” The test covers all four table rows and the following “Decision correspondence” and “Source legality” paragraphs.
* Formal architecture guide §10, “What the sensitive logic actually saw,” paragraphs beginning “Non-blocking arbitration” and “The source pops from FIFO_b at 12.”
* Core.RegSeq explains the registered decision. Core.NBDecision and Core.NBDecisionSnapshot govern the actual poll result.

## Run

After sourcing the kit environment, run `./build.sh && ./sim_sc` here.
Repeat with `./build.sh -D__SYNTHESIS__ && ./sim_sc`.
Pass a filename stem to `./sim_sc` for a VCD. See the [suite notes](../SCHEDULING_EXAMPLES.md).

## Why the grant changes

Each case has two one-entry FIFOs, two collectors and one decision.
B enters one cycle before polling begins. A arrives on the first or
second polling edge. The collectors call `pop_nb()` once per cycle until
success. The A-priority arbiter sees the registered results of polls
one and two. A success on the third edge arrives too late for the grant.

| Appendix L row | Pop B | Push A | Second A poll | Pop A | Grant edge | Winner | Check |
|---|---:|---:|---|---:|---:|---|---|
| RTL timing modeled in SystemC | 8 | 9 | Miss | 10 | 10 | B | Legal |
| Earlier source Push | 12 | 12 | Hit | 13 | 14 | A | Legal |
| Delayed source Push | 12 | 13 | Miss | 14 | 14 | B | Legal |
| Illegal mask | 12 | 12 | Forced miss | 14 | 14 | B | Reject at 13 |

The DUT gets the first polling cycle. The drivers set the arrival times.
Only the fourth case inserts a one-edge fault between the real A head
and the collector. No expected winner or expected poll result feeds the DUT.
The checker freezes the actual FIFO occupancy before each edge and checks
the collector's recorded result after the update. It catches the forced
miss because A was already occupied at the start of cycle 13.

A successful suite run **requires** exactly that rejection. The delayed
and masked cases have identical Pop times and the same winner. Only the
delayed case has legal polls under the stated FIFO law. Legality here
covers this decision and the tested trace. A full history comparison or
an actual RTL simulation would require separate evidence.

## Poll alignment

In this mini_matchlib version, CATAPULT_VIEW waits inside `pop_nb()`.
DIRECT_PORT checks its skid slot immediately. The collector adjusts where
it waits so the first result lands on the same labeled edge and retries
remain one cycle apart. No data is available early enough to prefetch
before the first specified poll. The checker requires each success to
coincide with its actual FIFO read in these particular runs.
