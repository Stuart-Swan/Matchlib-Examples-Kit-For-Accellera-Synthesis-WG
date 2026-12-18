# 100 · What does a successful PushNB mean at the pins?

**Supplemental experiment.** The test and timing choices below extend the cited rules.

## Document references · 17 December 2026

* Scheduling rules, Core.10a, Core.NBDecision, Core.ReturnedAtCycle, Core.PolicyS-Sim and Appendix H §3, especially the instruction to check actual library behavior. See Appendix G E4.
* Formal architecture guide §3, “Which signal decides a poll?” and “Same-cycle rendezvous”, §8 on Policy S and skid storage, and §11 BF1–BF4.

## Run both builds

After sourcing the kit environment, run `./build.sh && ./sim_sc` here.
Repeat with `./build.sh -D__SYNTHESIS__ && ./sim_sc`. Pass a filename
stem to `./sim_sc` to save a VCD. See the [suite notes](../SCHEDULING_EXAMPLES.md).

## Exercise the ordinary API on one link

There is one mini_matchlib message channel, with no explicit FIFO. Both
endpoints use the unmodified library calls. For trial k from 0 to 255,
the high nibble selects writer attempts and the low nibble selects
reader attempts over four successive slots, low bit first. A writer
offers byte (17k + t + 1) modulo 256, t = 0 through 3. A failed attempt
is never retried under the same identity. Two read-only slots drain
the link, followed by two idle slots. Trial k starts on edge 8k + 1.

A slot indexes the **return** of an attempted call. CATAPULT_VIEW
nonblocking calls wait internally for the edge. DIRECT_PORT returns
immediately, so each driver waits before the call. Each status is 0 for
idle, 1 for failure or 2 for success. A failed read contributes no data.
The test compares two concrete library schedules and records their
different boundary behavior.

| Observation across all trials | Default | Policy S |
|---|---:|---:|
| Writer attempts | 512 | 512 |
| Successful PushNB calls | 472 | 256 |
| Pin handshakes by the end of drain | 472 | 256 |
| Successful Pops in the four slots | 232 | 256 |
| Successful Pops during drain | 240 | 0 |
| Successful PushNB without a reader poll in that slot | 236 | 0 |
| Peak successful writes minus successful reads | 2 | 0 |

For Policy S the number of common attempts is 4 × 8 × 8. The two calls
succeed on the same handshake. For the default build the monitor models
the pending output offer and the input skid separately. It checks both
sides of the wire on every edge using the differences between cumulative
write successes, physical handshakes and read successes.

## Reproduce the two-word case

Trial 0x30 has two consecutive writer attempts and no ordinary reader
poll. Inspect the default trace on these suite edges.

| Edge | API event | Pin event | Unread successes after edge |
|---|---|---|---:|
| 385 | PushNB(49) succeeds | None | 1 |
| 386 | PushNB(50) succeeds | 49 transfers | 2 |
| 387–388 | None | 50 held valid | 2 |
| 389 | PopNB returns 49 | 50 still held | 1 |
| 390 | PopNB returns 50 | 50 transfers | 0 |

With Policy S, both writer attempts miss because no receiver polls
in those slots. The two drain polls also miss.

## How to interpret Appendix H

In this kit's DIRECT_PORT implementation, PushNB can succeed by placing
a pending offer in out_buf_dat and setting out_buf_vld. Out_sim_port
drives the pins and clears the pending flag on a transfer. In_sim_port
can retain the earlier word until PopNB reads it. These operations are
in the kit's new_connections.h. The experiment infers both counts from
public observations and never reads those private fields.

Appendix H's one input skid description alone is insufficient to predict
**API return counts** on this test. A pending output offer has yet to
cross the wire. Counting it as a second completed wire transfer would
be wrong. This observation supplies no independent evidence for another
RTL FIFO slot or any particular formal process-facing boundary. Such a
mapping needs its own handshake, capacity and attribution checks.
