# 112 · Where does the feedback wait disappear?

## Document references · 17 December 2026

* Scheduling rules, Appendix N on circular backpressure, Core.PolicyS-Sim, Appendix H §3, B-faithfulness BF1–BF4 and E4.
* Formal architecture guide §§8 and 11 on service, channel capacity and storage completeness. This is a supplemental sweep extending [075](../rules_075_feedback_wait/README.md).

## Run both builds

After sourcing the kit environment, run `./build.sh && ./sim_sc` here.
Repeat with `./build.sh -D__SYNTHESIS__ && ./sim_sc`. Pass a filename
stem to `./sim_sc` to save a VCD. See the [suite notes](../SCHEDULING_EXAMPLES.md).

## Fixed four-word bursts, variable capacity

Each of two symmetric stations must complete four outgoing transfers
before its first receive. Both directions have the same FIFO depth D,
optional separate one-word stage, and either an explicit pin reader or
an ordinary Pop reader. The senders count wire handshakes in every
trial. This isolates receive-side prefetch from pending output offers.

The table gives the **minimum D** that lets both stations finish. The
test runs D = 1 through 4 in all four arrangements.

| Arrival path | Default | Policy S |
|---|---:|---:|
| FIFO to explicit reader | 4 | 4 |
| FIFO plus stage to explicit reader | 3 | 3 |
| FIFO to ordinary Pop | 3 | 4 |
| FIFO plus stage to ordinary Pop | 2 | 3 |

In this network each side can commit D plus one per additional available
location before the reader starts. The stage adds one. The default
ordinary input can prefetch one. The explicit reader and the Policy S
input wait for the consuming process. Thus 8 of 16 default trials and
6 of 16 Policy S trials complete. Equal capacity need not mean equal
latency. The unstaged depth-four pin trial finishes on edge 8, whereas
depth three with a separate stage finishes on edge 11.

The monitor follows admissions, internal moves, deliveries, application
reads and payload order on both paths. With fewer than four usable
locations both paths fill, each sender holds its next word and neither
station can reach its first receive. No movement or outside input can
free space. This closed state explains the deadlock. The checker samples
it through edge 26. The threshold depends on the fixed burst size,
initially empty queues, symmetric paths and send-before-receive program.
