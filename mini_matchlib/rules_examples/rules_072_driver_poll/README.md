# 072 · Software service and a waiting producer

## Document references · 17 December 2026

* Scheduling rules Appendix N, “Back-pressure with bounded stall”, the software driver under “Best-effort” external masters and Lemma B3. See Appendix H §3 for the reader skid.
* Formal architecture guide §8, “Exposure, service and the theorem”, especially “What Lemma B3 proves”. See also §11, BF1 on storage completeness.

## Run both builds

After sourcing the kit environment, run `./build.sh && ./sim_sc` here.
Repeat with `./build.sh -D__SYNTHESIS__ && ./sim_sc`. Pass a filename
stem to `./sim_sc` to save a VCD. See the [suite notes](../SCHEDULING_EXAMPLES.md).

## Where is the missing peer?

One producer sends 17 and 42 to a one-entry FIFO. A scheduled software
driver can poll it. For this experiment the separate driver service
promise is one successful software read within three edges whenever
there is an unread word at edge entry. Count FIFO and skid together.
An admission on edge 1 starts that window on edge 2. A read on edge 4
meets the deadline. This bound is a chosen instance of Appendix N's N.

| Trial and mode | FIFO read edges | Second Push | Driver reads | First missed deadline |
|---|---|---|---|---|
| timely, both | 4, 7 | 5 | 4, 7 | none |
| late, both | 6, 9 | 7 | 6, 9 | 4 |
| absent, both | none | none | none | 4 |
| poll, default | 2, 7 | 3 | 6, 9 | 4 |
| idle, default | 2 | 3 | none | 4 |
| poll, Policy S | 6, 9 | 7 | 6, 9 | 4 |
| idle, Policy S | none | none | none | 4 |

The first three trials use explicit one-edge ready pulses. The last
two initialize a library input. In poll the driver calls PopNB twice.
In idle it never calls PopNB. The default reader skid takes 17 on edge 2
even in idle. The second word enters the FIFO on edge 3. Both words
are still outstanding at the end of that trial. Policy S leaves 17
in the FIFO and the second Push outstanding.

The checker derives skid occupancy from physical reads minus software
successes. It checks the complete inventory and every returned byte.
A missed software deadline can coexist with correct FIFO handshakes.
Zero in the console denotes no such event through edge 11.
