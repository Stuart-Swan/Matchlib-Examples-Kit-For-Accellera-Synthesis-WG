# 051 · Retired or canceled at RESET

## Document references · 17 December 2026

* Scheduling rules Appendix S.3, “Registered fact checks.” See Core.NBDecision, Core.RegisteredResetBatch RBP1, Core.RegisteredFactBatch FB1 and J.LocalResetContracts RB2.
* Formal architecture guide §5, “What survives an affecting reset,” and §7, “Registered reset and R2C facts.”

## Run both builds

After sourcing the kit environment, run `./build.sh && ./sim_sc` here.
Repeat with `./build.sh -D__SYNTHESIS__ && ./sim_sc`. Pass a filename
stem to `./sim_sc` to save a VCD. See the [suite notes](../SCHEDULING_EXAMPLES.md).

## Does the old attempt have a result?

The two endpoints of a zero-capacity link share a local reset. Call 1
is pending before edge 2. The reset priority is fixed per instance.
In the eligible trials the controller applies the one-edge PopNB decision
to the settled input before clearing the reader. In the reset-only
trials both endpoints suppress their offers. The producer's planned byte
in suppressed never appears as a valid offer.

| Trial | Edge 2 transfer | Selected result for call 1 | Reader after RESET |
|---|---|---|---|
| failed | None | False | Empty |
| canceled | None | Absent | Empty |
| delivered | 0x31 | True | Empty |
| suppressed | None | Absent | Empty |

Both builds use explicit ready, valid and data on this link. The
`retired` tap identifies a completed decision. A zero `success` bit by
itself cannot distinguish the first two rows. The monitor samples the
old data on a handshake and retains any decision before RESET. It also
checks that the old request and local operand are cleared.

The reader reaches fresh START on edge 3. All trials transfer 0x5a under
call 2 on edge 4. That success supplies no missing result for call 1.
