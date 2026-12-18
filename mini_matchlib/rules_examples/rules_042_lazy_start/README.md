# 042 · When the start message comes after the data

## Document references · 17 December 2026

* Scheduling rules Appendix K, K.CT.LazySimulation.Example (singleton case), K.CT.LazyInventory, K.CT.SerialWitness and the failure disposition of K.CT.LazySerial. See also Core.PolicyS and Appendix H §3.
* Formal architecture guide §8, “Example with one ingress entry and two staging locations,” including “Empty staging is not automatically usable slack.”

## Run both builds

After sourcing the kit environment, run `./build.sh && ./sim_sc` here.
Repeat with `./build.sh -D__SYNTHESIS__ && ./sim_sc`. Pass a filename
stem to `./sim_sc` to save a VCD. See the [suite notes](../SCHEDULING_EXAMPLES.md).

## How much of the same storage can the producer use?

The data path has one ingress entry and two optional registered
positions A and B. Each move needs an empty destination on entry to the
edge. The ordinary selector moves whenever it can. The lazy selector
requires the matching issued, unretired Pop. Only one Pop is pending.
Neither selector changes the physical capacity of three.

With the first demand delayed until edge 7, the producer sends 10, 11
and 12. Both builds give the following pin timings.

| Selector | Data admissions | Moves into A | Retirements | Peak inventory |
|---|---|---|---|---:|
| Ordinary | 1, 3, 5 | 2, 4, 9 | 7, 9, 11 | 3 |
| Lazy | 1, 8, 11 | 7, 10, 13 | 9, 12, 15 | 2 |

## Wait for start before issuing the first Pop

Now the producer makes two library Push calls for 10 and 11, then
pushes token 99 into a separate one-entry start FIFO. The consumer
calls Pop on start before exposing its first data demand.

| Build and selector | Admit 11 | Admit start | First demand | Retire 10, 11 |
|---|---:|---:|---:|---|
| Policy S, ordinary | 3 | 4 | 6 | 6, 8 |
| Policy S, lazy | Pending | Absent | Absent | Neither |
| Default, ordinary | 3 | 2 | 4 | 4, 6 |
| Default, lazy | 5 | 2 | 4 | 6, 9 |

The serial lazy trial holds 10 in ingress and 11 on the producer pins
through edge 17. Both staging positions are empty. The producer waits
for space before reaching start. The consumer waits for start before
issuing the Pop that would allow movement. This is an inconclusive
lazy witness attempt for the implementation.

In DIRECT_PORT the second data call can return before admission. Start
can enter its FIFO on edge 2. The test checks call returns and physical
ownership separately. The selector in dut.h supplies the lazy movement
rule explicitly in each build.
