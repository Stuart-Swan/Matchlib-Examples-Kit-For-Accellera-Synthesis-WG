# 013 · A configuration Read after a blocking Pop

## Document references · 17 December 2026

* Scheduling rules, RULE 1, Core.5 “Sequential signal bindings,” “Logical Read items” and “Continuation test for a sequential Read.” See Core.AnchorConfigObservation CO1, CO4 and Appendix J, J.StableRead-Reduction.
* Formal architecture guide §5, “Direct inputs and retained values,” especially “A branch after a Pop” and “Which observation fits?”

## Run both builds

After sourcing the kit environment, run `./build.sh && ./sim_sc` here.
Repeat with `./build.sh -D__SYNTHESIS__ && ./sim_sc`. Pass a filename
stem to `./sim_sc` to save a VCD. See the [suite notes](../SCHEDULING_EXAMPLES.md).

## Fix the prefix before choosing a branch

At the initial unary wait a on edge 1, the reset-stable input cfg is 7.
The testbench waits until 7.5 ns, after the 7 ns anchor, to choose the
continuation. Only the environment drives this choice. When supplied, the
bit crosses the input pins on edge 4. The result crosses on edge 5.
There is no intervening synchronization and no FINISH_P convention.

| Continuation | Binding at a | Executions of cfg.read() | Result |
|---|---:|---:|---|
| yes | 7 | 1 | 7 |
| no | 7 | 0 | 0 |
| pending | 7 | 0 through the cut | No output through edge 8 |

A monitor records the CO1 value at a independently of the expression.
The two completed paths refute both unconditional choices for a process
Read at a. The true branch refutes absence. On the false branch the
invocation ends normally without an evaluation, refuting presence. The
pending prefix alone cannot decide membership. In this example Core.5
therefore supplies a binding alone. Selecting that conditional process
Read would fail RULE 1. The observer's configuration record is a separate
choice under CO1 and CO4.

## Compare the substituted execution

Three additional instances use 7 at the same conditional expression site.
They retain the branch, the Pop and the Push. The checker compares the
pin transfers, values and pending case with the original runs. It also
checks that the substituted instances never evaluate cfg. This tests the
message behavior of the StableRead reduction on the specified inputs.

In the default build, the Push returns to the caller after the Pop on
edge 4 and the result transfers on 5. In Policy S, the Push also returns
on 5. Both paths complete before the cross-run check.
