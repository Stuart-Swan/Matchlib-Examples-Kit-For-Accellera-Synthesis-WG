# 040 · Request assertion, gating and backpressure

## Document references · 17 December 2026

* Scheduling rules Appendix B, B.OF.Request, B.OF.Service and “Sequential request assertion” under B.CT.Control. See Core.10 GQ1 and GQ2, Core.IC and Core.TransferLaw.
* Formal architecture guide §9, “Sequential request assertion” under “What the controller must do.” See also §3 on request attribution and persistence.

## Run both builds

After sourcing the kit environment, run `./build.sh && ./sim_sc` here.
Repeat with `./build.sh -D__SYNTHESIS__ && ./sim_sc`. Pass a filename
stem to `./sim_sc` to save a VCD. See the [suite notes](../SCHEDULING_EXAMPLES.md).

## Fix two request interpretations before the run

The producer reaches its sequential control site on edge 2. The target
Push carries 42. An optional earlier Push of 17 fills the single-entry
FIFO on edge 1. Its ready is the old-space test. The gate is stateless.
The monitor checks two candidate mappings in parallel for every edge.

* GQ1 places the boundary upstream. The operation owns intent, and the complementary signal is gate AND FIFO ready.
* GQ2 places the boundary at the FIFO. The operation owns physical valid, which is intent AND gate. The complementary signal is FIFO ready.

Both equations must predict the same physical handshake, owner, byte
and FIFO effects. A mapping that withdraws an issued blocking request
is rejected even when the eventual byte is correct. The simulation
checks each candidate consistently from start to finish.

| Trial | First request GQ1 / GQ2 | Target commit | Finding |
|---|---|---:|---|
| full | 2 / 2 | None | The request persists. The FIFO stays full. |
| released | 2 / 2 | 6 | The reader removes 17 on 5. Space is available on 6. |
| later_gate | 2 / 4 | 6 | Both mappings persist from their own first assertion. |
| withdrawal | 2 / 2 | 6 | The gate falls on 3. GQ2 violates persistence. |
| no_request | None / None | None | Both fail request service despite an empty FIFO. |
| no_operand | None / None | None | The required operand never becomes available. |
| later_operand | 4 / 4 | 4 | The site is reached before the operand is ready. |
| closed | 2 / None | None | GQ2 fails request service. GQ1 has a persistent request with a permanently closed complementary gate. |

All inputs become constant when the driver terminates after edge 5.
The test checks the complete stationary state on 9 and 10. A missing
request in that state with continuing eligibility is a repeatable
refusal. The selected launch and grant logic contains no hidden timer.

These explicit mini_matchlib pins exercise the same equations in both
builds. Passing the assertion check alone gives no service guarantee
for a permanently closed gate, missing operand or absent consumer.
