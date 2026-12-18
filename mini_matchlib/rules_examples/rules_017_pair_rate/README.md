# 017 · When two input paths can sustain one pair per cycle

## Document references · 17 December 2026

* Scheduling rules Appendix Q, “Example (two inputs with early staging, source-facing paired Pops at stage 3, II=1 under the stated sustained-flow conditions),” especially “E3 and the iteration boundary” and “Storage accounting.” See Q.CT.InputStaging and Q.CT.Groups.
* Formal architecture guide §5, “Reading the Appendix Q rate example,” and §9, “When equal issue cycles matter.”

## Run both builds

After sourcing the kit environment, run `./build.sh && ./sim_sc` here.
Repeat with `./build.sh -D__SYNTHESIS__ && ./sim_sc`. Pass a filename
stem to `./sim_sc` to save a VCD. See the [suite notes](../SCHEDULING_EXAMPLES.md).

## Separate early movement from process-facing calls

Each producer sends six words. The two input FIFOs feed two independent
chains with two registered positions apiece. The paths may shift and
replace departing words. The old FIFO occupancy alone supplies ingress
space. No extra credit limit applies. The first batch issues on edge 4
after fixed initialization, independently of data arrival.

The stage-3 join samples both old terminal words atomically. Stage 4
offers the packed pair through an ordinary blocking Push on a separate
port. The stage-3 request number is j+1 for group j and zero when idle.
It distinguishes successive issues when the request level stays high.
The first pair is (10, 80), with 10 in the high byte.

| Build | Trial | Pair retirement edges | Output transfer edges |
|---|---|---|---|
| Default | flow, F=2 | 4, 5, 6, 7, 8, 9 | 5, 6, 7, 8, 9, 10 |
| Default | shallow, F=1 | 4, 6, 8, 10, 12, 14 | 5, 7, 9, 11, 13, 15 |
| Default | held, F=2 | 4, 5, 8, 9, 10, 11 | 7, 8, 9, 10, 11, 12 |
| Policy S | flow or shallow | 4, 6, 8, 10, 12, 14 | 5, 7, 9, 11, 13, 15 |
| Policy S | held, F=2 | 4, 8, 10, 12, 14, 16 | 7, 9, 11, 13, 15, 17 |

## Read the difference between builds

Both builds run the same loop. In the default build the output port
can accept a prepared pair and let the process continue. In flow, the
preceding Push and next pair first appear on their respective pins on
the same edge. In held, the port keeps the first pair stable on 5–7.
The second pair has already retired on 5. Its pending Push holds that
value separately while the port is busy. No third batch issues on 6 or 7.

Policy S waits for the preceding output handshake before starting the
next batch. With one ingress entry, even the default build cannot admit
a new word on the edge draining a full FIFO. The second request then
waits for its items. Input captures and moves carry no process Pop label.

This experiment measures six transfers under the stated service schedules.
The port and process can hold different pairs. Example 016 instead has
one exclusively reserved result position. Its two-cycle lower bound
applies to that storage organization.
