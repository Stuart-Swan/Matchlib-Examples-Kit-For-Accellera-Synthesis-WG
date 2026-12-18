# 007 · One settled signal network, two observation slices

## Document references · 17 December 2026

* Scheduling rules Appendix J, J.R2CEdgeSample, especially “Changing the slice.” See also J.R2CSuccession and the emission rule in G.R2CResetLedger.
* Formal architecture guide §5, “R2C signals from one settled snapshot” and “One execution, two observation slices.”

## Run both builds

After sourcing the kit environment, run `./build.sh && ./sim_sc` here.
Repeat with `./build.sh -D__SYNTHESIS__ && ./sim_sc`. Pass a filename
stem to `./sim_sc` to save a VCD. See the [suite notes](../SCHEDULING_EXAMPLES.md).

## Prediction and check

Two SystemC methods compute the low eight bits of the sum z and its low
bit p. The consumer and all observers sample the same settled values
before the register updates. Each observer keeps its own emission history.
The console shows the ordinal of each emission or a dash for a stutter.

| Edge | Settled (a, b, z, p) | Ordinary p | Ordinary (z, p) | Cycle-locked p | p with a fresh request on 4 |
|---|---|---:|---:|---:|---:|
| 1 | (1, 2, 3, 1) | 1 | 1 | 1 | 1 |
| 2 | (4, 5, 9, 1) | – | 2 | 2 | – |
| 3 | (4, 5, 9, 1) | – | – | 3 | – |
| 4 | (4, 5, 9, 1) | – | – | 4 | 2 |
| 5 | (250, 9, 3, 1) | – | 3 | 5 | – |

Edges 1 and 2 reproduce the guide's table. The value of p is unchanged,
so the second ordinary p emission is absent. The wider slice emits because
z changed. In the checker, `(z << 1) | p` stores the whole pair in one
record. Ordinals start at one for each observer.

Edges 3–5 are additional controls for repetition, a fresh record and
modulo-256 arithmetic. The consumer saves 3 on edge 1 and later pushes that
saved operand. The output pins transfer 3 on edge 4 while the live sum
is 9. An implementation recomputing from the current registers fails.

These are observations of one active epoch. No affecting reset, intermediate
propagation events or changes to the DUT are needed to distinguish the slices.
