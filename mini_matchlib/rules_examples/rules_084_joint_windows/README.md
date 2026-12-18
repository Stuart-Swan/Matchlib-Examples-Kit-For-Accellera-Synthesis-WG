# 084 · When do two permissions overlap?

**Supplemental experiment.** The test and timing choices below extend the cited rules.

## Document references · 17 December 2026

* Scheduling rules, B.CT.Guard, “Joint form”, “Finite-response realization” and “B.CT.Guard scope and composition”, B.CT.Joint, Core.TransferLaw.
* Formal architecture guide §9, the two-FIFO atomic Pop and “What the head proves”. Alternating member readiness cannot establish joint readiness.

## Run both builds

After sourcing the kit environment, run `./build.sh && ./sim_sc` here.
Repeat with `./build.sh -D__SYNTHESIS__ && ./sim_sc`. Pass a filename
stem to `./sim_sc` to save a VCD. See the [suite notes](../SCHEDULING_EXAMPLES.md).

## Experiment

Both matching old heads are present in depth-one FIFOs. A single atomic Pop
request stays pending until both retire. Two external permission bits feed one
guard. These bits may change freely. Neither producer withdraws a blocking offer.
The DUT drives both ready pins explicitly and captures both data fields on
the single eligible handshake. It has no partial capture slots.

For trial `k` (0 through 255), the setup edge `6*k+1` admits bytes `k`
and `255-k`. The high and low nibbles of `k` supply the two four-edge
permission patterns, least significant bit first. A fifth edge grants both
permissions unconditionally. A pair that already retired cannot fire again.
The receiver continuously accepts the packed 16-bit result on the edge
after retirement, including when that edge also sets up the next trial.

## Predictions and checks

| First joint permission after setup | 1 | 2 | 3 | 4 | Recovery at 5 |
|---|---:|---:|---:|---:|---:|
| Trials in either build | 64 | 48 | 36 | 27 | 81 |

Each earlier miss has three possible bit pairs. The first joint grant has
one, and each subsequent sample has four. This gives 175 in-window fires.
Of the 81 misses, **50 have nonempty patterns on both sides**. For example,
the masks `0101` and `1010` never overlap. Repeating that pattern forever
without recovery would never enable this guard.

The monitor computes the first set bit of the mask intersection independently
of the DUT. It checks each applied bit, both old heads, both handshakes,
occupancy after the edge, and all 256 outputs in order. The forced grant
provides service in this fixture only. This sweep checks the finite cases
and makes no fairness assumption about an arbitrary external environment.
