# 076 · When a finite source run suffices

## Document references · 17 December 2026

* Scheduling rules Appendix R.6, “Carrier check”, and Appendix J, J.SafeTransfer-HistCovOn[3b] and J.RefProjCoverOn. See also Core.IssueFair.
* Formal architecture guide §6, “One source execution covering the source domain”, especially “Why a finite carrier can suffice”.

## Run both builds

After sourcing the kit environment, run `./build.sh && ./sim_sc` here.
Repeat with `./build.sh -D__SYNTHESIS__ && ./sim_sc`. Pass a filename
stem to `./sim_sc` to save a VCD. See the [suite notes](../SCHEDULING_EXAMPLES.md).

## Pause the actual SystemC run after x

Only two ordered Pushes to a depth-two FIFO are retained. Their fixed
keys are x and y and their bytes are 17 and 23. No consumer drains the
FIFO. Before starting, fix the source domain A and target domain D
through edge 1. The property is “y is absent”.

On edge 1 both source and target accept x. The simulation pauses after
the update, snapshots the source ideals and checks exact coverage of D.
An ideal keeps complete groups and all of their required predecessors.

| Source carrier | Ideals | Property on all ideals |
|---|---|---|
| Through edge 1 | empty, x | holds |
| Extended through y | empty, x, xy | fails on xy |

The same simulation resumes. Source y transfers on edge 3 and target y
on edge 4. Expanding A to include every reachable prefix must include
at least that observed xy history. It already refutes coverage by the
short carrier. E4 excludes the y-only subset in both calculations.

A third controller reaches y but defers Issue beyond the run. Finite
issue fairness supplies no later step on that prefix. Explicit request
timing is the same in both builds. The gates model finite scheduling
choices with no additional synchronization retained in the history.
