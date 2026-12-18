# 111 · Evidence for an untaken conditional operation

## Document references · 17 December 2026

* Scheduling rules, Appendix K, K.CT.CtrlSupport, K.CT.Closure and K.CT.Alignment. See also B.CT.Control.
* Formal architecture guide §8, “The finite witness and prerequisite graph”, especially the negative decision for an untaken conditional site.

## Run both builds

After sourcing the kit environment, run `./build.sh && ./sim_sc` here.
Repeat with `./build.sh -D__SYNTHESIS__ && ./sim_sc`. Pass a filename
stem to `./sim_sc` to save a VCD. See the [suite notes](../SCHEDULING_EXAMPLES.md).

## What supports the third receipt?

This supplemental test fixes a three-command source path. Every command
needs a receipt. Only an odd byte requires a blocking audit before its
receipt. The final receipt is the target. The control record for each
site uses its command ordinal, input value, low-bit evaluator and result.
The testbench checks the observations against that fixed path. Branch
records add no transfers to the witness.

| Command ordinal | Byte | Audit decision | Required receipt |
|---|---:|---|---:|
| 0 | 36 | absent | 64 |
| 1 | 37 | present | 65 |
| 2 | 36 | absent | 66 |

The audit sink holds off through edge 6. At edge 5 the middle audit is
pending with no completed audit yet. It transfers 161 on edge 7. Both
builds check the command, decision and receipt ordinals separately, so
input prefetch cannot stand in for branch evaluation.

The faulty DUT suppresses the audit while returning all three receipts.
It fails the membership check. Four further edits to copies of the good
records must also fail. Delete a negative decision, borrow the first
36 for the second 36, erase the audit and claim a false branch, or
erase just the audit. A missing record alone leaves the certificate
inconclusive. The faulty DUT actually omits required work.

The test exercises this fixed control and membership obligation. A
full completion certificate also requires the other support, placement
and service obligations for the chosen execution domain.
