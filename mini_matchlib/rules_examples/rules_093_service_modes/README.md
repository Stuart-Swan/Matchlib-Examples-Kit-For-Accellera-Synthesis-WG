# 093 · Can both service assumptions hold?

## Document references · 17 December 2026

* Formal architecture guide §8, “Can the assumptions hold together?” and the preceding admission, service and profile checks. See §11 on engineering sign-off.
* Scheduling rules Appendix M.7a, “Joint realizability for engineering sign-off” and “Evidence and disposition”, and Appendix K, K.CT.QualifiedExecution [1]–[3].

## Run both builds

After sourcing the kit environment, run `./build.sh && ./sim_sc` here.
Repeat with `./build.sh -D__SYNTHESIS__ && ./sim_sc`. Pass a filename
stem to `./sim_sc` to save a VCD. See the [suite notes](../SCHEDULING_EXAMPLES.md).

## First test the assumptions

One shared worker can be in exactly one mode on each service edge.
Two requests carrying 17 and 25 are present at the first opportunity.
Each persists until its own mode serves it. The worker sends the sum
after both transfers. Acceptance of that sum is the workload target.

The guide's two contracts require mode A throughout and mode B throughout,
both from initialization. The mode is Boolean. At the first required
sample, false satisfies A alone and true satisfies B alone. That exhausts
the two possible values. No later service can repair the contradiction.
Hence the conjunction has an empty execution domain for this worker.
A conditional guarantee on that domain would say nothing about delivery.

## Contrast with a compatible contract

A **different** experiment requires each mode at least once within the
first two opportunities. It is still open after the first sample. The
decision depends only on the mode sequence. The checker separately tests
request persistence, the actual services and delivery of the sum.

| Mode sequence | Constant clauses still possible | Two-opportunity check | Output |
|---|---|---|---|
| AA repeating | A only | Miss | None through edge 8 |
| BB repeating | B only | Miss | None through edge 8 |
| AB repeating | Neither | Met | 42 on edge 3 |
| BA repeating | Neither | Met | 42 on edge 3 |

In the VCD, possible is a mask with A = 1 and B = 2. The cover code
is 0 while open, 1 when met and 2 on a miss. Each build uses explicit
service pins and an ordinary blocking result channel. Every trial is
checked, including those without acceptance. The incompatibility follows
from the first-sample truth table. The finite simulations alone would
be insufficient to rule out other executions of a general controller.
