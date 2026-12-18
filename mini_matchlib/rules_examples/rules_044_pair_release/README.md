# 044 · A staggered pair and a cyclic floor certificate

## Document references · 17 December 2026

* Scheduling rules Appendix K, K.CT.StaggeredPairDemandQualification, K.CT.StaggeredDemandWitness, K.CT.StaggeredASlack, K.CT.StaggeredARelease and K.CT.StaggeredDemandCertificate. See Q.CT.StaggeredInputStaging and B.CT.Joint.
* Formal architecture guide §8, “Separate staggered-demand completion routes,” especially “Example of the certificate gap.”

## Run both builds

After sourcing the kit environment, run `./build.sh && ./sim_sc` here.
Repeat with `./build.sh -D__SYNTHESIS__ && ./sim_sc`. Pass a filename
stem to `./sim_sc` to save a VCD. See the [suite notes](../SCHEDULING_EXAMPLES.md).

## An early a-only position

A0 and A1 admit 10 and 11 on channel a. B0 admits 20 on b. Each
ingress has depth one with no extra credit cap. The producer calls
A0, A1 and B0 in that order. The consumer issues the whole batch
without waiting for data. It retires (10,20) in one terminal group G.

In staggered, position 0 acquires a alone. Position 1 joins that
resident with the old b head. In coupled, position 0 requires both
heads and position 1 moves the complete pair. Both terminal ready,
valid and data interfaces are explicit. No individual retirement can
occur. Byte 11 remains in the a ingress after G.

| Trial | Acquire a0 | A1 | B0 | Enter position 1 | Retire G |
|---|---:|---:|---:|---:|---:|
| staggered | 2 | 3 | 4 | 5 | 6 |
| late_demand (issue on 4) | 4 | 5 | 6 | 7 | 8 |
| coupled | Pending | Pending | Absent | Absent | Absent |
| library_pair, default | 2 | 3 | 2 | 3 | 4 |
| library_joint, default | 3 | 4 | 2 | 4 | 5 |

The first three trials wait for the actual Push handshakes in both
builds. The library trials use ordinary Push calls. Under Policy S
they reproduce staggered and coupled. In DIRECT_PORT, B0 can enter
before A1, which changes the producer-order assumption of the graph
test. The coupled serial control stays blocked through edge 11.

## Why one proof route fails

For the completed serial staggered trials the monitor checks the
actual issue and acquisition before building the four-unit graph.
The standard floor adds G → A1. With A1 → B0 and B0 → G this closes
a cycle. The staggered proof instead uses the issued batch and the
matching A0 admission for release. In this instance the batch has no
prior placement operation. After eliminating the release node, A0 → A1
also appears in producer order. The support is checked separately.

The monitor tests all orderings until it finds a topological ordering
or exhausts them. Requiring B0 for the early release recreates a cycle.
Deleting B0 from G's matching inputs leaves an acyclic but incomplete
graph. Both errors are rejected. This checks the small dependency
example and its movement trace. General placement, exposure and
service obligations remain separate.
