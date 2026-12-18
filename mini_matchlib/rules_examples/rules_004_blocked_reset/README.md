# 004 · Reset with two blocked Pushes

## Document references · 17 December 2026

* Scheduling rules Appendix J, “Example J.BlockedPipelineReset (informative reset-priority trace),” including its edge table, “What the reset clears” and “Hold and release.”
* Formal architecture guide §5, “What is still live when RESET arrives?” See “Follow the words” and “Count each word once.”
* For the port-configuration comparison see Core.PolicyS-Sim and Appendix H §3.

## Run

After sourcing the kit environment, run `./build.sh -D__SYNTHESIS__ && ./sim_sc`
here for the documented serial trace. Then run `./build.sh && ./sim_sc`
for the default comparison. Pass a filename stem to `./sim_sc` for a VCD.
See the [suite notes](../SCHEDULING_EXAMPLES.md).

## Prediction and check

P copies one word between two independent depth-one FIFOs. The receiver
keeps ready low. Nothing can leave the output FIFO, even into a skid slot.
The same active-low synchronous reset covers the producer, P, the receiver
and both FIFOs. The monitor remains outside the reset scope.

| Edge | Input FIFO after edge | P holds | Output FIFO after edge | Policy S observation |
|---|---|---|---|---|
| 1 | 0 | – | – | Empty input blocks P's Pop |
| 2 | – | 0 | – | Producer must retain 1 |
| 3 | 1 | – | 0 | Two independent Pushes commit |
| 4 | – | 1 | 0 | Producer must retain 2 |
| 5 | 2 | 1 | 0 | P's Push of 1 is blocked |
| 6 | 2 | 1 | 0 | Producer also has 3 pending |
| 7 | – | – | – | Reset only |
| 8–9 | – | – | – | Hold without another reset event |

The program prints -1 for an empty location. On edge 7 it checks the
old ownership and outstanding offers before the update, then checks that
both FIFOs, P and the pending Pushes are clear. The pre-reset history
retains three input Pushes, two input Pops, one output Push and zero
output Pops. Discarding a word does not create a Pop. Word 3 never entered.

## Why the default run differs

The document stipulates serial calls and a held word until the output Push
commits. In DIRECT_PORT, P's `push(1)` can return while the pin offer of 1
still waits. P takes 2 on edge 6 and waits inside `push(2)`. Thus the
input FIFO is empty, P holds 2, the output FIFO holds 0, and 3 and 1
remain offered on the two Push interfaces. There are three physical input
Pops in this run. The test checks this difference explicitly using API
return counts and pin transfers. It never counts the blocked offer of 1 as
a second output admission. Both runs end during reset hold.
