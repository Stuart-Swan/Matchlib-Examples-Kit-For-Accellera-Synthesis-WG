# 041 · Both requests at one FIFO boundary

## Document references · 17 December 2026

* Scheduling rules, Normative Formal Core, Lemma B3 “Conditional primitive-channel discharge,” Core.IC, E4 and Core.TransferLaw. See also Appendix N, “B3 (derived primitive discharge).”
* Formal architecture guide §8, “Exposure, service and the theorem,” especially “What Lemma B3 proves.”

## Run both builds

After sourcing the kit environment, run `./build.sh && ./sim_sc` here.
Repeat with `./build.sh -D__SYNTHESIS__ && ./sim_sc`. Pass a filename
stem to `./sim_sc` to save a VCD. See the [suite notes](../SCHEDULING_EXAMPLES.md).

## One sampled edge with both requests present

The sender offers 42 and the receiver requests a word on edge 2.
The full and interior cases preload 17 on edge 1. A FIFO uses the
old head and old space. At zero capacity both owners bind to one
ready/valid/data interface. That handshake is one indivisible unit.

| Case | Depth | Target Push | Pop and byte | Final inventory |
|---|---:|---:|---|---|
| empty | 1 | 2 | 3 returns 42 | Empty |
| full | 1 | 3 | 2 returns 17 | 42 |
| interior | 2 | 2 | 2 returns 17 | 42 |
| rendezvous | 0 | 2 | 2 returns 42 | Empty |
| empty_nb | 1 | 2 | Fails on 2 | 42 |
| full_nb | 1 | Fails on 2 | 2 returns 17 | Empty |

The first two trials check the still-outstanding blocking request on
the next eligible edge. Empty fall-through and full replacement would
both violate the predictions. The last two use one-cycle nonblocking
attempts. No request carries over from a failed poll.

The monitor compares the sampled pins, the returned value and status,
and occupancy after every edge. Both builds test the same boundary.
Policy S uses the library calls. DIRECT_PORT uses explicit pins to
keep the attempt at the measured interface. Clocks continue and no
reset intervenes. Coupled guards require their own analysis.
