# 023 · Recorder backlog and identity across wrap

## Document references · 17 December 2026

* Scheduling rules Appendix L, “Incremental replay and recording,” especially “Online replay and record integrity,” “Example recorder check” and “Bound capacity by the maximum backlog or detect overflow.” See L.Noninterference.
* Formal architecture guide §10, “When the next step must extend the same run” and “Interpreting a comparison,” especially “Unreliable acceptance data.”

## Run both builds

After sourcing the kit environment, run `./build.sh && ./sim_sc` here.
Repeat with `./build.sh -D__SYNTHESIS__ && ./sim_sc`. Pass a filename
stem to `./sim_sc` to save a VCD. See the [suite notes](../SCHEDULING_EXAMPLES.md).

## Count the sampling stage

The DUT sends eight bytes on consecutive edges. All three recorders
observe the very same ready, valid and data signals through read-only
ports. The receiver always accepts. A separate replay sink first accepts
on edge 5. Each recorder has one sampling register and a queue. The
register can move into a queue position vacated by replay on that edge.
This replacement rule belongs to the recorder.

For the intact recorder, C counts original transfers, R counts replay
retirements and C − R equals the number of occupied positions after
each edge. The queue alone understates the high-water mark.

| After edge | C | R | Queue | Sample | C − R |
|---|---:|---:|---:|---:|---:|
| 1 | 1 | 0 | 0 | 1 | 1 |
| 4 | 4 | 0 | 3 | 1 | 4 |
| 5 | 5 | 1 | 3 | 1 | 4 |
| 8 | 8 | 4 | 3 | 1 | 4 |
| 9 | 8 | 5 | 3 | 0 | 3 |
| 12 | 8 | 8 | 0 | 0 | 0 |

The test checks every old replay head and every retained record,
including the simultaneous retirement and capture edges 5–8. At the
edge-8 cut, four later records still await replay.

## Two faulty controls

* **small** has a two-entry queue plus one sample. On 4 it counts the
  fourth occurrence but cannot store it. The sticky overflow flag
  identifies the problem. The last intact prefix ends on 3. Replay
  ultimately retires seven records.
* **alias** has sufficient space. The payload and the low two sequence
  bits repeat after four transfers. The faulty encoder drops the
  generation for ordinal 4 and stores a duplicate of ordinal 0.
  Inventory counts stay correct. The sampling-register check catches
  this on 5, leaving edge 4 as the last intact prefix. A replay-head-only
  check first sees the error on 9.

The simulation requires both faults to be detected. Neither can stall
the original stream. Comparisons that require the damaged evidence
remain unsupported. This trial covers one reset epoch, one record kind
and a small sequence field chosen to exercise wrap.
