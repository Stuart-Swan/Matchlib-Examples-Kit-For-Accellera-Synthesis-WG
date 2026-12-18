# 009 · Lazy staging with one atomic input pair

## Document references · 17 December 2026

* Scheduling rules Appendix K, “Atomic-batch case of K.CT.LazySimulation.Example” and “Qualification check for the staged example.” See K.CT.GroupSerialWitness, K.CT.LazySimulation.DemandVisibility and Appendix R.6, “Atomic input check.”
* Formal architecture guide §8, “Example with one ingress entry and two staging locations,” especially “Atomic-batch example” and “Checking the plain FIFO in this batch.”

## Run both builds

After sourcing the kit environment, run `./build.sh && ./sim_sc` here.
Repeat with `./build.sh -D__SYNTHESIS__ && ./sim_sc`. Pass a filename
stem to `./sim_sc` to save a VCD. See the [suite notes](../SCHEDULING_EXAMPLES.md).

## Experiment

The producer calls `c.push(a)`, `c.push(b)` and `e.push(x)` in that order.
The values are a = 11, b = 22 and x = 77. Both ingress FIFOs have depth one.
Only c has a staged variant. No extra credit cap applies.

The consumer issues a complete request for the pair on edge 3 regardless
of arrival. It has one retirement handshake per member and checks both
old operands together. The two variants use the same producer and the
same joint retirement rule.

* **Staged** adds two optional one-word locations on c. The outstanding
  group demand lets a advance without x. Once a is staged, it owns this
  demand. No second demand exists for b. That word must stay in ingress.
* **Plain** connects c's old head directly to the joint retirement site.
  Releasing the c slot now requires the pair itself to retire.

| Build and path | Admit b | Admit x | Retire (a, x) |
|---|---:|---:|---:|
| Policy S, staged | 4 | 5 | 6 |
| Policy S, plain | – | – | – |
| Default, staged | 4 | 2 | 5 |
| Default, plain | 4 | 2 | 3 |

## What the comparison establishes

In the documented serial case, a enters c on edge 1. The pending b cannot
enter on 2. Issuing the group on 3 lets a move. On 4 it reaches the second
location and b enters the newly available ingress. The producer can now
send x. The pair retires together on 6, leaving b in ingress.

With the plain FIFO, the serial producer cannot reach the call for x
while the Push of b blocks. The consumer cannot remove a without x.
The monitor checks this whole state through edge 10. A bounded run alone
does not prove an arbitrary implementation deadlocked.

In DIRECT_PORT the call for b can return before its physical admission.
The producer offers x early, and e retains its old head until the group
fires. In this run the plain control makes progress. This changes the
issue behavior assumed by the serial example. The explicit staging
selector remains the same in both builds. The compiler flag itself
does not implement lazy selection.

The staging rule here is specialized to one batch, one demand on c and
two optional locations. Its retirement uses explicit ready, valid and
data signals. Sequential Pops would change the experiment.
