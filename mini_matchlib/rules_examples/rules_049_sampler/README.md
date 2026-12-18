# 049 · A real sampler and an independent change detector

## Document references · 17 December 2026

* Scheduling rules Appendix R.6, R2C audit, and Appendix G, “Representation and evidence,” “Samplers and the environment” and “R2C unit-generation convention.” See also Appendix S.3, “Construction checks.”
* Formal architecture guide §5, “R2C signals from one settled snapshot” and “No observation or an erased observation?”

## Run both builds

After sourcing the kit environment, run `./build.sh && ./sim_sc` here.
Repeat with `./build.sh -D__SYNTHESIS__ && ./sim_sc`. Pass a filename
stem to `./sim_sc` to save a VCD. See the [suite notes](../SCHEDULING_EXAMPLES.md).

## What the execution supplies

An eight-bit sum z feeds a second SystemC method that computes its low
bit p. The sampler takes z on even edges and reports 9 + 10 + 12 = 31
on edge 7. The environment independently keeps the first z and each
subsequent change. Its history is 3, 9, 10, 12.

A change from 3 to 9 or from 10 to 12 leaves p unchanged. At each
z change a probe runs in the same evaluation phase as the parity method.
The old parity input remains visible until signal update. This lets the
probe reject two premature snapshots even though p already has the right
value. At each clock edge the monitor requires the completed computation.

## Four views of the same six samples

C is active with both Write labels defined on all six edges. Each valid
selected slice therefore participates on every edge, including cycle lock.
The fresh view of p uses each actual sample and a proof-only request on
edges 3 and 4. The entries below are cumulative emission counts.

| Edge | z | Ordinary p | Ordinary (z,p) | Fresh p | Cycle-locked p |
|---|---:|---:|---:|---:|---:|
| 1 | 3 | 1 | 1 | 1 | 1 |
| 2 | 9 | 1 | 2 | 2 | 2 |
| 3 | 9 | 1 | 2 | 3 | 3 |
| 4 | 10 | 2 | 3 | 4 | 4 |
| 5 | 10 | 2 | 3 | 4 | 5 |
| 6 | 12 | 2 | 4 | 5 | 6 |

Edge 3 adds a record without a sampler action. On edge 4 the changed
bit, actual action and request yield one record together. An incomplete
evidence mask on edge 2 fails the wider declaration's evidence check.
The full simulated values still establish participation and the second
emission. Selecting an empty slice is rejected in both modes.

With C unselected there is no C ledger. Erasing both of the first two
wide units instead leaves two proof ordinals and their succession edge.
The monitor enumerates the three ideals before erasure and just the
empty ideal afterward.
