# 109 · Two settled networks and one missing ready

## Document references · 17 December 2026

* Scheduling rules, Core.SettleRootAgreement SR1–SR3, Core.QSync, Core.11 and Appendix S.4 on QM. This is a supplemental truth-table experiment.
* Formal architecture guide §3 on settling and the distinction between QF, QSafe and QM. Compare [059](../rules_059_join_polls/README.md) for poll ownership at a join.

## Run both builds

After sourcing the kit environment, run `./build.sh && ./sim_sc` here.
Repeat with `./build.sh -D__SYNTHESIS__ && ./sim_sc`. Pass a filename
stem to `./sim_sc` to save a VCD. See the [suite notes](../SCHEDULING_EXAMPLES.md).

## Compare the full boundary at a fixed edge

Four SystemC networks receive the same sweep of inputs except for one
deliberately altered gate root. Mask bits 0, 1, 2, 3 specify A request,
B request, downstream ready and gate. Mask m is applied for edge m+1.
Each root assignment represents independent one-edge attempts. The sink
can decline an attempt. There is no held blocking offer across trials.

The direct model computes the three handshake outputs in one method.
A second model factors out pair presence and service permission. Its
second method uses those settled terms. Both use explicit pin logic in
both builds. Only pre-edge samples count. Intermediate delta-cycle
values are outside the selected boundary.

| Network | Observation across all 16 masks |
|---|---|
| ref | A ready at 14, 15. B ready at 13, 15. Output valid at 11, 15. Transfer at 15. |
| good | Same handshake and valid payloads. The 14 invalid payloads may differ. |
| idle | Gates A ready by A's own request. Mask 14 exposes the missing availability. Every transfer still matches. |
| stale | Receives gate low on mask 15. All three transfers disappear together. |

The monitor checks payload whenever output valid is high, including the
declined offer at mask 11. The idle fault changes an equation (SR3).
The stale fault changes a root (SR1) while keeping the factored equations.
All networks are acyclic. Separate deterministic settling cannot establish
cross-model agreement. The finite sweep covers the Boolean roots at the
specified data values and does not prove general operational realization.
