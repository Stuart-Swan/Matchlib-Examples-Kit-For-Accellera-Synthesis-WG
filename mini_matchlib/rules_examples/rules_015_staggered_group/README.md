# 015 · Staggered acquisition of one three-input group

## Document references · 17 December 2026

* Scheduling rules Appendix K, the informative three-channel example immediately after K.CT.StaggeredDemandCertificate. See K.CT.FiniteStaggeredDemandQualification, K.CT.FiniteStaggeredRelease and Appendix Q, Q.CT.StaggeredInputGroupSpine, including its transition and matching laws.
* Formal architecture guide §8, “Separate staggered-demand completion routes,” especially “Which admissions release item 1?” and “Why separate the two uses?”

## Run both builds

After sourcing the kit environment, run `./build.sh && ./sim_sc` here.
Repeat with `./build.sh -D__SYNTHESIS__ && ./sim_sc`. Pass a filename
stem to `./sim_sc` to save a VCD. See the [suite notes](../SCHEDULING_EXAMPLES.md).

## Reproduce the two different release conditions

Each channel has a depth-one ingress. There is no extra credit cap.
The producer calls Push for a0, a1, b0, b1 and c0 in that order. Their
values are 10, 11, 20, 21 and 30. The consumer issues exactly one complete
batch, independent of arrival. There is no request for the next group.

| Position | Action on entry | Matching admissions required so far |
|---|---|---|
| 0 | Acquire old a0 | a0 |
| 1 | Move a0 and acquire old b0 | a0, b0 |
| 2 | Move a0 and b0 and acquire old c0 | a0, b0, c0 |

Each position uses registers. Entry never consumes a newly admitted
head. At the terminal, all three ready/valid/data legs retire the tuple
(10, 20, 30) together. Words 11 and 21 stay in ingress. After each edge
the monitor checks each FIFO count plus the number of staged items on
that channel against admissions minus joint retirements. Console masks
use a = 1, b = 2 and c = 4. Only mask 7 can retire.

## Predicted edges for this producer and service schedule

| Build | Demand | Admit a0, a1, b0, b1, c0 | Enter 0, 1, 2 | Retire |
|---|---:|---|---|---:|
| Policy S | 1 | 1, 3, 4, 6, 7 | 2, 5, 8 | 9 |
| Policy S | 4 | 1, 5, 6, 8, 9 | 4, 7, 10 | 11 |
| Default | 1 | 1, 3, 2, 4, 3 | 2, 3, 4 | 5 |
| Default | 4 | 1, 5, 2, 6, 3 | 4, 5, 6 | 7 |

The serial run shows that a1 enters before b0 and b1 enters before c0.
In the default build the producer can return from a buffered call before
the FIFO admits its word. Later ports can therefore admit words earlier.
The second trial delays the entire demand to edge 4. No acquisition may
use that demand before it is issued, even if the operands are available.

## Check the serial dependency graph

For Policy S, `support.h` takes the membership observed at each acquisition
and checks the direct release requirements against the fixed offsets.
It constructs the six-vertex graph for these five admissions and one
completed group, including serial producer order and all three matching
edges into the group. The demand has no earlier message prerequisite.

* Separate release supports {a} for a1 and {a,b} for b1 give an acyclic graph.
* Merging the supports adds b0 before a1, a cycle with the producer order.
* Dropping b0 from the second release leaves an acyclic graph with missing
  direct support. The admission-set check catches this independently.

The serial producer graph is specific to that schedule. Both builds
check the physical movement and the complete group. These checks cover
the stated support example and do not discharge the general completion
theorem or the service obligations of an arbitrary controller.
