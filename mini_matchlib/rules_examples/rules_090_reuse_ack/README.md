# 090 · When may a producer reuse a resource?

**Supplemental experiment.** The test and timing choices below extend the cited rules.

## Document references · 17 December 2026

* Scheduling rules, “Avoiding Pre-HLS and Post-HLS Simulation Mismatches”, the paragraph on unidirectional message passing and opposite-direction channels. See Appendix H §3 and Core.PolicyS-Sim.
* Formal architecture guide §§2–3 on FIFO accounting, Issue and Commit, §8 on the distinction between Policy S and retained skid storage, and §11 BF1. Compare [085 · Reset after prefetch](../rules_085_skid_restart/README.md).

## Run both builds

After sourcing the kit environment, run `./build.sh && ./sim_sc` here.
Repeat with `./build.sh -D__SYNTHESIS__ && ./sim_sc`. Pass a filename
stem to `./sim_sc` to save a VCD. See the [suite notes](../SCHEDULING_EXAMPLES.md).

## Resource contract

A request names a single resource, tag 0x31. The worker still needs it
for two clocks after its Pop returns. Reuse is safe only if the worker
finished on a strictly earlier edge. A separate message marks the actual
handoff to the next owner. The checker observes the handoff at the pins.
No application data races or shared-memory writes are needed.

The issuer sends the reuse message immediately after Push returns, after
four additional waits, or after receiving a matching acknowledgment.
Two one-entry FIFOs carry the request and reply. In the first two trials
the reply is drained after issuing reuse, so it provides no protection.
The fast worker calls Pop immediately. The slow worker waits six clocks.
The worker always sends its reply after its last use. Every endpoint uses
the ordinary library API.

## Expected edges

The request enters the forward FIFO on edge 2 in both builds. The Push
call returns on edge 1 in the default build and on 2 under Policy S.
The default reader can prefetch before the worker calls Pop.

| Build and worker | FIFO head transfer | Worker Pop return | Last use | Immediate reuse | Timed reuse | Acknowledged reuse |
|---|---:|---:|---:|---:|---:|---:|
| Default fast | 3 | 3 | 5 | **2** | 6 | 8 |
| Default slow | 3 | 6 | 8 | **2** | **6** | 11 |
| Policy S fast | 3 | 3 | 5 | **3** | 7 | 8 |
| Policy S slow | 7 | 7 | 9 | **3** | **7** | 12 |

Bold entries are expected violations. The reverse FIFO accepts the reply
one edge after last use. Its read normally follows one edge later.
In the fast Policy S timed trial, reuse itself commits on edge 7. Only
then can the issuer attempt the reply Pop, so it drains on edge 8.

The monitor checks both FIFO inventories, every tag, API return times,
completion and the three expected violations per build. Only one request
is outstanding here. Acknowledgment establishes a causal ordering for
that request. It supplies no common synchronization edge and no general
direct-input update protocol.
