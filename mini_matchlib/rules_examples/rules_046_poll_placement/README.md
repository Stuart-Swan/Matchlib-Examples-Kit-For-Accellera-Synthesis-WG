# 046 · A failed poll and the first qualifying step

## Document references · 17 December 2026

* Scheduling rules Appendix S.3, “Exact-prefix checks” and “Positive ERB2 cases.” See Core.RegisteredR2CBatch, ERB2 source completion and intervening steps, Core.4 and B4.
* Formal architecture guide §5, “When does an R2C unit enter source history?” See “Follow one failed poll” and “Quiescence before close.”

## Run both builds

After sourcing the kit environment, run `./build.sh && ./sim_sc` here.
Repeat with `./build.sh -D__SYNTHESIS__ && ./sim_sc`. Pass a filename
stem to `./sim_sc` to save a VCD. See the [suite notes](../SCHEDULING_EXAMPLES.md).

## Prediction and check

A register drives z = 7 throughout. Observe its combinational Write in
ordinary mode. A reader attempts a PopNB on an empty link on each of two
edges. The shared trial adds a single independent transfer of 42 on edge 1.
The reader uses the serial library call in Policy S and a one-edge ready
pulse in DIRECT_PORT to keep the attempt at this boundary.

Use the suffix starting at the settled snapshot. There is one decision
step, shared with the transfer if present, followed by close. In this
source interpretation only the transfer independently qualifies that step.
The monitor uses the settled pins and the reader's retirement count to
reconstruct these cuts. The three VCD fields below store the cumulative
number of C records after each cut of the indicated edge.

| Trial and edge | at_settle | at_poll | at_close | Close |
|---|---:|---:|---:|---|
| alone 1 | 0 | 0 | 1 | Emits |
| shared 1 | 0 | 1 | 1 | Silent |
| either 2 | 1 | 1 | 1 | Silent |

The false result enters F at retirement on each edge. Each failure counts
once for the caller under B4. The isolated pending poll prevents
quiescence. A transition already carrying the peer transfer is observable.
After the poll, only the clock advance remains, so the empty normalization
suffices for both the emitting and the silent close. The monitor excludes
the advance from this test and then processes it separately.
