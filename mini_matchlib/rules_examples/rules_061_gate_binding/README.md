# 061 · Two meanings of a gated request

## Document references · 17 December 2026

* Scheduling rules, Normative Formal Core, Core.10 “Endpoint-owned boundary request,” GQ1 and GQ2. See Core.IC(1) and Core.TransferLaw TL2.
* Formal architecture guide §3, “Scheduling and request attribution,” especially the paragraph “Stall gating has two sufficient bindings in Core.10.” See also §10, “Where timing may change.”

## Run both builds

After sourcing the kit environment, run `./build.sh && ./sim_sc` here.
Repeat with `./build.sh -D__SYNTHESIS__ && ./sim_sc`. Pass a filename
stem to `./sim_sc` to save a VCD. See the [suite notes](../SCHEDULING_EXAMPLES.md).

## Which request must persist?

The owner wants to send 42 from edge 1. The peer holds ready from
edge 3. In the first three trials the gate opens on 2, closes on 3
and opens again on 4. The last trial omits the opening on 2. There is
no intervening storage. The binding is fixed before simulation.

| Trial | Process-owned request | Issue | Transfer | Expected verdict |
|---|---|---:|---:|---|
| gq1 | Upstream valid | 1 | 4 | Accept |
| gq2 | Downstream valid, with a retained grant | 2 | 3 | Accept |
| bad | Downstream valid, grant withdrawn | 2 | 4 | Reject on 3 |
| late | Downstream valid, gate initially closed | 4 | 4 | Accept |

In gq1 the actual complementary ready is gate AND peer ready. The
downstream valid is the upstream request AND gate. The monitor checks
both transfer equations on each edge and checks data and retirement.
When the gate closes, downstream valid can fall while the owner keeps
its request asserted.

In gq2 the gate may postpone Issue. Once an offer appears the controller
holds its grant until the handshake. The bad trial instead drops valid
under backpressure. Its downstream pins match gq1 on all six edges.
Checking the declared owner exposes the violation.

Both builds use explicit mini_matchlib pins so the two boundary views
contain no hidden queue. This exercises the request lifecycle. A
separate staging proof would still need independent placement evidence.
