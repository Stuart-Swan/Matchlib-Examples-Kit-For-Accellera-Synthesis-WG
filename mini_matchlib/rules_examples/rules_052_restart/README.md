# 052 · Repeated RESET and interrupted initialization

## Document references · 17 December 2026

* Scheduling rules Appendix S.3, “Registered fact checks,” Core.RegisteredResetBatch RBP0–RBP2, Core.RegisteredFactBatch FB1–FB2, Core.ResetEpochAdvance and J.LocalResetContracts RB0.
* Formal architecture guide §5, “What survives an affecting reset,” particularly the occurrence and hold convention, and §7, “Registered reset and R2C facts.”

## Run both builds

After sourcing the kit environment, run `./build.sh && ./sim_sc` here.
Repeat with `./build.sh -D__SYNTHESIS__ && ./sim_sc`. Pass a filename
stem to `./sim_sc` to save a VCD. See the [suite notes](../SCHEDULING_EXAMPLES.md).

## Same reset wire, different histories

The monitored suffix begins in the initial running epoch. A local reset
puts the controller in held state. It requires two successive released
edges to reach user code. The monitor counts actual RESET pulses for
this scope and attaches the latest ordinal to each observed START.

| Trial | Asserted edges | RESET edges | Fresh START | START epoch |
|---|---|---|---|---:|
| entry | 2, 3, 5 | 2, 5 | 7 | 2 |
| repeat | 2, 3, 5 | 2, 3, 5 | 7 | 3 |
| hold | 2 through 10 | 2 | None through 10 | None |

On edge 3 the first two controllers have identical reset state.
Only repeat adds a RESET fact. Edge 4 begins initialization. Edge 5
interrupts it before START. The next initialization starts on 6 and
reaches user code on 7. A reporter outside the local reset scope sees
this pulse on 8 and transfers byte 100 on 9.

The checker compares the selected RESET and START inventory at each
prefix. An assertion that the inventory is unchanged across edge 7
must fail for the two releasing controllers. The hold trial ends without
assuming a later release. The check concerns these selected facts only.
