# 033 · Count and mask in a configured loop

## Document references · 17 December 2026

* Scheduling rules Appendix J, “Configuration examples” immediately after J.ConfigBatch-MessageSafe. See CO2–CO4, J.ConfigInventoryAndValues and J.ConfigValueContracts CVG1–CVG2.
* Formal architecture guide §5, “Direct inputs and retained values,” especially the CO2/CO4 alternative following “One update, two later Reads.” See also §11, “Read evidence.”

## Run both builds

After sourcing the kit environment, run `./build.sh && ./sim_sc` here.
Repeat with `./build.sh -D__SYNTHESIS__ && ./sim_sc`. Pass a filename
stem to `./sim_sc` to save a VCD. See the [suite notes](../SCHEDULING_EXAMPLES.md).

## One record, variable work

The reader asserts sync ready before the environment supplies valid.
The commit on edge 2 binds count and mask in one complete record.
The monitor takes both fields from that handshake, before any later Pop.
It counts physical evaluations for diagnostics. Those counts create no
observable process Read of either designated configuration field.

The loop tests count before every iteration and once more on normal
exit. Each iteration pops an eight-bit word and pushes the bitwise AND
with mask. A zero input bypasses the mask expression. The mask at the
transaction is 0xf0 in all trials.

| Trial | Count | Loop tests | Mask uses | Output bytes |
|---|---:|---:|---:|---|
| zero | 0 | 1 | 0 | None |
| blocked | 1 | 1 | 0 | None through edge 11 |
| skip | 1 | 2 | 0 | 0x00 |
| data | 2 | 3 | 2 | 0xd0, 0x60 |
| unstable | 2 | 3 | 2 | 0x06, 0x60. Must detect a violation. |

The data trials send 0xd6 and 0x6b on edges 5 and 8. The producer
adjusts the time after the first library Push returns to keep those input
edges fixed across builds. The output pins transfer on 6 and 9. The
default loop can advance to the next bound test on 5 and 8. Under
Policy S it waits for the output handshakes on 6 and 9.

## Detect an unisolated old use

The unstable driver changes the mask to 0x0f on edge 4 without a new
transaction and restores 0xf0 for edge 6. The checker must first detect
the stability violation on 4, the wrong physical operand after the Pop
on 5 and the corrupted output on 6. The original configuration record
never changes. The blocked run tests a finite open prefix only.
