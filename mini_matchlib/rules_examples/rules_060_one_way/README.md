# 060 · Repeated samples on one-way interfaces

## Document references · 17 December 2026

* Scheduling rules Appendix E, “One-Way Handshake Protocols,” especially the fixed-rate signal processing example, and Appendix G, “One-way signal-handshake protocols with run-time assertions.”
* Formal architecture guide §3, “When does a message call return?” See the paragraph on the one-way handshake refinement and repeated values.

## Run both builds

After sourcing the kit environment, run `./build.sh && ./sim_sc` here.
Repeat with `./build.sh -D__SYNTHESIS__ && ./sim_sc`. Pass a filename
stem to `./sim_sc` to save a VCD. See the [suite notes](../SCHEDULING_EXAMPLES.md).

## Count every eligible sample

The receiver has data and valid. The producer has data and ready.
Neither receives the missing handshake signal. The two mini_matchlib
reference channels add that signal and hold it high on eligible edges.
Both references use the actual data pins. Separate diagnostic taps
report receiver acceptance and producer supply. They do not influence
the reference handshakes.

The present signals are high on edges 1, 2, 4 and 6. Both references
must carry 9, 9, 15 and 21. The two adjacent 9s are distinct samples.
The next producer word is held across each low-ready gap.

| Trial | Receiver accepts | Sum | Producer supplies | First violation |
|---|---:|---:|---:|---|
| good | 4 | 54 | 4 | None |
| busy | 3 | 45 | 4 | Receiver on 2 |
| empty | 4 | 54 | 3 | Producer on 2 |

In empty the old 9 remains on the bus when the second sample is
unavailable. A data comparison alone passes. In busy the caller sees
the expected waveform even though the receiver loses a word. The
simulation must reject both controls at the affected edge.

The two builds use direct pin access for the reference channels.
The assertions cover these finite traces. The general protocol
transformation also requires the missing-signal invariant across all
admitted executions.
