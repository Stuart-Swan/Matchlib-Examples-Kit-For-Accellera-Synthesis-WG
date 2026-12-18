# 043 · Classifying a Push on the retirement edge

## Document references · 17 December 2026

* Scheduling rules Appendix K, K.CT.LazyInventory, K.CT.LazySlack (including its mandatory-transfer counterexample), K.CT.LazyClosure and K.CT.LazyRank.
* Formal architecture guide §8, “How the witness supplies release evidence” and “When the bound ends.”

## Run both builds

After sourcing the kit environment, run `./build.sh && ./sim_sc` here.
Repeat with `./build.sh -D__SYNTHESIS__ && ./sim_sc`. Pass a filename
stem to `./sim_sc` to save a VCD. See the [suite notes](../SCHEDULING_EXAMPLES.md).

## The guide's edge 0 is suite edge 1

D0 is the issued demand for item 0. Pk is the admission of item k.
The producer uses explicit pins so both builds record the same issue
and retirement clocks. Compute A = k − r from the number r of earlier
retirements before applying anything on the current edge.

| Trial | Ingress depth | D0 issue | First move | Target admission | D0 retires | Admission class |
|---|---:|---:|---:|---|---:|---|
| tie | 1 | 1 | 2 | P1 on 3 | 3 | Extra slack |
| later | 1 | 1 | 2 | P1 on 3 | 4 | Extra slack |
| limited | 1 | 1 | 2 | P1 on 5 | 4 | Ordinary |
| forced | 2 | 4 | 2 | P2 on 5 | 6 | Extra slack, earlier movement fails |
| covered | 2 | 2 | 2 | P2 on 5 | 6 | Extra slack |

In tie, one item is staged at the start of edge 3. The simultaneous
retirement does not reduce A for that admission. At the end of that
edge D0 is complete. With the guide's zero-based clocks the modified
ranks are D0 = (0,1) and P1 = (2,0). The floor predecessor is already
available in the witness. In later, a second registered location
postpones D0. The same ranks apply, but a cut just after P1 still has
a pending demand. Inventory briefly reaches two. In limited, a credit
cap of one prevents admission until the edge after D0 retires.

## Why checking admissions alone misses an error

The last two trials use a compulsory first hop and a fixed terminal
grant on 6. P0 enters on 1, P1 on 3, P2 on 5. At P1, A = 1 is ordinary.
At P2, A = 2 and the staged owner has a pending demand. Both trials
pass those local admission checks. Only covered had a demand when
the mandatory movement occurred on 2. The forced trace must fail
the movement audit despite its increasing local ranks.

Simulation stops after edge 6. The local rank comparison checks the
matching and release edges shown here. It does not certify a complete
dependency graph or provide a continuation for an arbitrary prefix.
