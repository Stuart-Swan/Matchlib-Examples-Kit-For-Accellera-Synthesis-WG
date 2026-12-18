# 094 · Reversing one endpoint can stop both channels

**Supplemental experiment.** The test and timing choices below extend the cited rules.

## Document references · 17 December 2026

* Scheduling rules, “Basic Conceptual Model”, “Additional Options for Scheduling Message-passing Interfaces”, Core.PolicyS-Sim on the crossed two-rendezvous case, Appendix G E3/E4 and Appendix H §3.
* Formal architecture guide §2, “Three kinds of order”, and §3, “Same-cycle rendezvous” and the R4/E3 cut test. Compare [075 · Feedback wait](../rules_075_feedback_wait/README.md).

## Run both builds

After sourcing the kit environment, run `./build.sh && ./sim_sc` here.
Repeat with `./build.sh -D__SYNTHESIS__ && ./sim_sc`. Pass a filename
stem to `./sim_sc` to save a VCD. See the [suite notes](../SCHEDULING_EXAMPLES.md).

## One change to the order on Q

P sends 17 on A before receiving 42 on B. Q should receive A before
sending B. With serial, explicit zero-storage endpoints, A transfers
on edge 1 and B on edge 2. Now reverse the requests on Q alone, holding
the same data, peer and capacities. Q offers B without ever issuing the
earlier Pop of A. The Issue check fails immediately on edge 1.

Both senders hold valid while both readies remain low. The checker tests
ten edges, including the pending data. The controller equations explain
the persistent wait. Each ready depends on that process completing its
first Push. Neither can advance, and no other input can break this state.
This is a modeled reversal, with no relaxed HLS option invoked.

## A separate source-order control

For the last two trials, **change the specified program** so both processes
send first. Their constant outgoing bytes do not depend on either return.
The explicit overlap controller permits the later requests in the same
window as their predecessors. These are two independent rendezvous
transfers. There is no atomic-group rule connecting them.

| Trial | Default | Policy S build |
|---|---|---|
| Original order, explicit serial pins | A at 1, B at 2 | A at 1, B at 2 |
| Reversal on Q, explicit serial pins | Closed wait | Closed wait |
| Crossed source, explicit overlap pins | Both at 1 | Both at 1 |
| Crossed source, ordinary Push then Pop | Both at 1 | Closed wait |

The explicit schedules stay fixed across builds. The last row exposes
the actual port and call behavior. Input prefetch in the default library
can allow both words to transfer. A ready pin there alone cannot identify
a source Pop Issue. The test makes no general inference about deadlock
from one passing run or about qualification of a mode permitting reversal.
