# 099 · A fixed-latency signal transactor

**Supplemental experiment.** The test and timing choices below extend the cited rules.

## Document references · 17 December 2026

* Scheduling rules Appendix D, “Modeling Latency-Sensitive Protocols”, Appendix F on cycle-accurate processes, and Appendix E on a missing complementary signal.
* Formal architecture guide §10 on isolating timing-sensitive blocks and observing their signal IO, and §3 on the one-way handshake invariant.

## Run both builds

After sourcing the kit environment, run `./build.sh && ./sim_sc` here.
Repeat with `./build.sh -D__SYNTHESIS__ && ./sim_sc`. Pass a filename
stem to `./sim_sc` to save a VCD. See the [suite notes](../SCHEDULING_EXAMPLES.md).

## Interface contract for this experiment

A message request carries an address. On the next edge the transactor
pulses strobe for one cycle and supplies that address. The device owes
a one-edge response pulse **exactly two edges after strobe** with data
3 × address + 1. The bus timing and arithmetic are chosen for this test.

Only one command can be outstanding. A reserved result register lets
the transactor accept the pulse independently of downstream readiness.
It holds that result until delivery and blocks further commands while
occupied. The cycle-accurate thread uses explicit pins. The driver uses
ordinary library Push calls. Both port modes check the same transfers.

| Trial | Commands | Strobes | Bus responses | Result deliveries |
|---|---|---|---|---|
| flow | 1, 6, 11 | 2, 7, 12 | 4, 9, 14 | 5, 10, 15 |
| held | 1, 9, 14 | 2, 10, 15 | 4, 12, 17 | 8, 13, 18 |
| late | 1, 9, 14 | 2, 10, 15 | 5, 12, 17 | 8, 13, 18 |

All three runs convert 7, 9, 7 into 22, 28, 22. In the held and late
trials, the sink first accepts on 8. Late misses the required bus pulse
on 4 and supplies it on 5. The message **transfers** match held even in
cycle numbers, while the first response offer and the bus timing differ.
The monitor must reject the bus behavior on 4. This demonstrates the
risk of checking only completed messages across an isolated interface.
