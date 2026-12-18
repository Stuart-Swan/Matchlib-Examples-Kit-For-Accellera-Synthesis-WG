# 108 · A coupled FIFO with commuting queue updates

## Document references · 17 December 2026

* Scheduling rules, Appendix S.5, “FIFO and anchor checks”, J.OrdinaryConstructiveProfile O2 and the C3 boundary-realization check. See also E4 and Core.11.
* Formal architecture guide §4, “A FIFO with two selected transfers”. Compare [030](../rules_030_fifo_order/README.md) for the ordinary FIFO order test.

## Run both builds

After sourcing the kit environment, run `./build.sh && ./sim_sc` here.
Repeat with `./build.sh -D__SYNTHESIS__ && ./sim_sc`. Pass a filename
stem to `./sim_sc` to save a VCD. See the [suite notes](../SCHEDULING_EXAMPLES.md).

## Freeze the handshakes before reordering the queue effects

The same depth-two FIFO stores 17, then 34. In the plain trial a permit
stream drains independently. In the coupled trials a stateless join
requires data and a permit together for admission. Its ready equation
depends on both old space and peer valid. The permit has no queue of its
own. The combined admission stays indivisible in the test.

When one entry is occupied and both actions fire, the monitor copies the
old queue twice. It applies the selected Push then Pop and Pop then Push.
Both take 17 and leave exactly [34]. It checks the real queue after the
SystemC update. Neither calculation re-evaluates a handshake midway.

| Trial | Second permit | Push and Pop together | First data ready differing from space | First partial admission |
|---|---:|---:|---:|---:|
| plain | 2 | 2 | none | none |
| aligned | 2 | 2 | 3, producer idle | none |
| late | 3 | 3 | 2, data pending | none |
| partial | 3 | none | none | 2 |

The first two transfer logs agree. On edge 3 the joined boundary withholds
ready in the absence of a permit, even with room in the queue. Thus the
combined boundary lies outside ordinary O2. The underlying FIFO still
obeys E4. The queue calculation is useful for general C3 once the coupled
handshakes are justified. It does not qualify the complete boundary.

The faulty adapter advertises space alone on the data leg while the FIFO
still needs a permit. It loses 34. Both builds retain the same exposed
pins and use ordinary Push calls for data.
