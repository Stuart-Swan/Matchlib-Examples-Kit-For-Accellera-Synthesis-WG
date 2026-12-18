# 012 · Ready at a frame boundary

## Document references · 17 December 2026

* Scheduling rules, Core.16(7) “Sync-boundary capacity withdrawal,” Core.SyncProtocol SP1–SP3, Appendix Q, Q.1(e), and Appendix M.7a “BF3 producer availability” and “BF3 shared ready.”
* Formal architecture guide §3, “Why an empty input stage can be unavailable” and “Which ready stays low?” See §11, “Idle check under BF3,” “Shared ready” and “Pipeline ramp-down check.”

## Run both builds

After sourcing the kit environment, run `./build.sh && ./sim_sc` here.
Repeat with `./build.sh -D__SYNTHESIS__ && ./sim_sc`. Pass a filename
stem to `./sim_sc` to save a VCD. See the [suite notes](../SCHEDULING_EXAMPLES.md).

## Check both terms of the ready equation

A shared input routes a pixel to either a current-frame bank or a bank
allocated exclusively to the next frame. Each holds one word. A current
pixel drains one edge after admission. The next pixel remains stored at
the cut. The two terms below give the actual mux during normal operation.

```cpp
now_term  = !select_next && !now_full;
next_term =  select_next && opened && !next_full;
ready     = now_term || next_term;
```

The controller reaches the synchronization before sample 4. Its
first ready offer is on 6. The guard opens only after the paired sync
completes. Even its committing sample still sees the old gate.

| Trial | Input from edge 4 | Sync commit | Admissions |
|---|---|---:|---|
| quiet | Idle until 7 | 6 | Next pixel 73 on 7 |
| busy | Next pixel held valid | 6 | Next pixel 73 on 7 |
| mux | Current pixel, then next pixel | 6 | Current 41 on 4, next 73 on 7 |
| late | Next pixel held valid | 8 | Next pixel 73 on 9 |

The shared port can assert ready on 4 for current work. The monitor
checks that only the current bank accepts it and that 41 drains on 5.
The late case checks the separate sync ready offer through two stalled
samples. The data port uses explicit ready logic in both builds.

## Why a transfer scoreboard can miss this error

During the protected interval the monitor also evaluates the guide's
faulty gate `ready = !valid` on the selected next-frame route. This
shadow equation never transfers a word. In the quiet trial it advertises
space on 4, 5 and 6, matching the correct gate's empty transfer log on
those samples while failing all three availability checks. The simulation
requires detection of these violations. The shadow never drives the DUT.
