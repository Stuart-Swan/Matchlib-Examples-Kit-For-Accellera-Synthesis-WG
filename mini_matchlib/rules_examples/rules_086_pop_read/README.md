# 086 · A changing signal across a blocking Pop

## Document references · 17 December 2026

* Scheduling rules, “Avoiding Pre-HLS and Post-HLS Simulation Mismatches”, RULE 1, the go / pop1 / i1 example and “Blocking operations between an access and its anchor”. See Core.5 and Appendix G R2/E2.
* Formal architecture guide §5, “Which value does the receiver see?” and “Direct inputs and retained values”, especially the ordinary signal rule for Sample_t. Compare [081 · Repeated Read](../rules_081_repeated_read/README.md).

## Run both builds

After sourcing the kit environment, run `./build.sh && ./sim_sc` here.
Repeat with `./build.sh -D__SYNTHESIS__ && ./sim_sc`. Pass a filename
stem to `./sim_sc` to save a VCD. See the [suite notes](../SCHEDULING_EXAMPLES.md).

## One iteration, two placements

The driver presents go on edge 2 with i1 = 5. The blocking Pop returns
10 on edge 5. The original code reads i1 after the call. The rewrite
reads i1 immediately after the successful go wait. Both compute the sum
(the example's local function is the identity) and present o1 for the
closing wait on edge 6. The wait internal to the Pop is a library delay.
The signal's preceding source anchor is still edge 2.

| i1 on edges 2–5 | Original output | Rewritten output | Required at 6 |
|---|---:|---:|---:|
| 5, 8, 11, 17 | 27 | 15 | 15 |
| 5, 5, 5, 5 | 15 | 15 | 15 |
| 5, 8, 11, 5 | 15 | 15 | 15 |

The test passes only if the first raw run disagrees with the binding
on edge 5 and all other runs agree. Returning to 5 at exactly the time
of the Pop can conceal the risk in a data-only test. The observer checks
the expression edge as well as the value. Both port builds have the same
schedule here because the sender deliberately waits until the Pop is pending.

This is a raw SystemC counterexample and a source rewrite. It predicts
no particular HLS tool's handling of the original model.
