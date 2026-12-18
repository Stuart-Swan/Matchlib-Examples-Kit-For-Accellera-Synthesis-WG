# 058 · Who owns a continuously asserted request?

## Document references · 17 December 2026

* Scheduling rules Appendix C, “Back-to-back request attribution under continuously asserted req,” Core.IC(1)–(5), Core.SyncFence and Appendix G E3 and E5.
* Formal architecture guide §3, “Scheduling and request attribution,” on the handoff at t+1, non-blocking successors and strictly later Issue after synchronization.

## Run both builds

After sourcing the kit environment, run `./build.sh && ./sim_sc` here.
Repeat with `./build.sh -D__SYNTHESIS__ && ./sim_sc`. Pass a filename
stem to `./sim_sc` to save a VCD. See the [suite notes](../SCHEDULING_EXAMPLES.md).

## One boundary, two calls, equal payloads

The first blocking Push issues on edge 1, holds byte 37 under backpressure,
and commits on edge 3. A prepared unary synchronization releases on that
same edge. Its release equation includes the old owner's handshake.
The next call lies in the following interval and must issue after edge 3.

| Trial | Owner at edge 4 | Second Issue | Result of second call |
|---|---|---:|---|
| adjacent | Call 2 | 4 | Blocking transfer on 6 |
| gap | None, valid low | 5 | Blocking transfer on 6 |
| bad | None, valid high | 5 | Transfer on 6, reject on 4 |
| miss | Call 2 | 4 | PushNB returns false on 4 |
| hit | Call 2 | 4 | PushNB transfers on 4 |

In adjacent the payload and valid pin never change at the handoff.
The issue pulse and owner tag identify the successor. In bad an
unowned asserted sample precedes its Issue. The two legal blocking
runs and the bad run all transfer 37 on edges 3 and 6. The checker
reconstructs the live owner from issue pulses, commits and poll
retirements and compares the decode and pins on every edge.

The request is explicitly process-owned at this boundary. Both builds
drive the ready, valid and data pins directly. A storage-side valid
signal would require its own ownership mapping.
