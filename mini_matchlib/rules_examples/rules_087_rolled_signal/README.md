# 087 · Ten iterations and one signal anchor

## Document references · 17 December 2026

* Scheduling rules, “Avoiding Pre-HLS and Post-HLS Simulation Mismatches”, rolled-loop example with i1 and o1, RULE 2, “Scope of RULE 2 for pipelining”, RULE 1 and Appendix G R2/E2.
* Formal architecture guide §5, the single-writer rule following “Which value does the receiver see?” and “Direct inputs and retained values”. Compare [031 · Write paths](../rules_031_write_paths/README.md).

## Run both builds

After sourcing the kit environment, run `./build.sh && ./sim_sc` here.
Repeat with `./build.sh -D__SYNTHESIS__ && ./sim_sc`. Pass a filename
stem to `./sim_sc` to save a VCD. See the [suite notes](../SCHEDULING_EXAMPLES.md).

## Which values can a receiver sample?

The driver presents 5 through 14 on edges 1 through 10. Each iteration i
multiplies its input by i, starting at zero. The raw loop performs all ten
reads and writes in one SystemC evaluation. Only the last value is visible
at the succeeding wait. The one-sample rewrite makes that intention explicit.
The per-iteration program instead requests ten interactions with real waits.
It is a different non-pipelined source contract.

| Instance | Succeeding edge or edges | Final sample | First disagreement |
|---|---|---:|---|
| raw, ten writes before one wait | 2 | 45 | None |
| once, hoisted input and final write | 2 | 45 | None |
| steps, one real wait per iteration | 2–11 | 126 | None |
| private_result, ten physical steps | 11 | 45 | None |
| exposed, intermediate writes | 11 | 45 | 3 |
| fresh, fresh input each step | 11 | 126 | 11 |

The last three rows model alternative implementations of the **single**
interval. The internal clocks implement steps and add no source anchors.
The chosen interface holds o1 at its previous value until the final write.
Exposing intermediate data first gives 5 on edge 3 even though the final
result is right. Resampling the input changes the result to 14 × 9.
Both controls must be diagnosed. The model does not invoke an HLS tool.

The monitor counts expression executions and samples o1 on every edge.
The first per-iteration write of zero is a real write even though the
pin does not change. A separate library message reports the final product
one edge after closure in both builds. The test uses no pipelined loop
and supplies no justification for adding waits inside one.
