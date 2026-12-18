# 071 · Priority, rotation and pre-grant eligibility

## Document references · 17 December 2026

* Scheduling rules Appendix N, “Priority arbiter example” and “Patterns that typically satisfy the fairness assumptions”. See B2, Core.TransferLaw TL2 and Appendix N on intermittent support.
* Formal architecture guide §8, “Exposure, service and the theorem”, paragraphs on Service(T), pre-grant eligibility and intermittent eligibility. See also §3, Core.SelectLatitude.

## Run both builds

After sourcing the kit environment, run `./build.sh && ./sim_sc` here.
Repeat with `./build.sh -D__SYNTHESIS__ && ./sim_sc`. Pass a filename
stem to `./sim_sc` to save a VCD. See the [suite notes](../SCHEDULING_EXAMPLES.md).

## Four runs under sustained high traffic

Two producers use blocking Pushes. A depth-two FIFO keeps the high input
supplied. A depth-one FIFO holds one low word, 91. The arbiter has standing
requests for both inputs. Low eligibility requires an available low head
and an independent resource. Grant selects the physical ready pin.
The scoreboard checks each resulting Pop, its data and the state update.

| Trial | Low eligible edges | First low grant | High grants through 10 |
|---|---|---|---|
| rotate | 2, 3 | 3 | 8 |
| burst, limit 2 | 2–4 | 4 | 8 |
| priority | 2–10 | none | 9 |
| gaps | 2, 4, 6, 8, 10 | none | 9 |

With fixed priority and continuous support, the high queue starts each
contested edge with one word and simultaneously loses and gains one.
Low stays full. Under the same infinite supply, clock and resource
assumptions this recurrence would deny low forever, violating B2 if
invoked. The bounded run checks nine opportunities. In gaps the longest
continuous run is one edge. Eventual service there would need a separate
argument. Neither denied request produces a low handshake to suppress.

The arbiter uses explicit input pins in both builds. A printed grant
edge of zero means no grant in the observation window.
