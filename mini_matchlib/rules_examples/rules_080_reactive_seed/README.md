# 080 · One seed and two reactive input streams

## Document references · 17 December 2026

* Scheduling rules Appendix J, J.EnvironmentContract and J.ProcessEnvClass, including “Fixed-stimulus interpretation (reactive environments)”. See also Appendix L, “Reactive testbenches”.
* Formal architecture guide §6, “What the monitor can observe” and “Reusable stimulus-class correspondence”. See §10 for the interrupt grant comparison.

## Run both builds

After sourcing the kit environment, run `./build.sh && ./sim_sc` here.
Repeat with `./build.sh -D__SYNTHESIS__ && ./sim_sc`. Pass a filename
stem to `./sim_sc` to save a VCD. See the [suite notes](../SCHEDULING_EXAMPLES.md).

## Same generator, same seed, same grant

Each testbench uses its own C++11 minstd_rand seeded with 17. Its
first draw produces command 62, asserting IRQ_b alone. The DUT pops
the request, waits one or four cycles and returns grant 2. The driver
waits for the actual grant and consumes the next random draw. Both
draws, the grant and the subsequent command are checked independently.

Choose a deadline of edge 4 for this experiment. In the timed pair the
driver sets bit 7 in the next command after a late grant. In the event
pair the driver still records the deadline verdict but generates the
command from the grant and random stream alone.

| Trial | Grant returns | Deadline | Random part | Next command | Command accepted |
|---|---|---|---|---|---|
| fast | 3 | met | 3 | 3 | 4 |
| slow | 6 | missed | 3 | 131 | 7 |
| event_fast | 3 | met | 3 | 3 | 4 |
| event_slow | 6 | missed | 3 | 3 | 7 |

An observation retaining only the grant identifies the same winner in
all four runs. It cannot decide the deadline. Even with identical code
and seed, copying fast's command 3 into slow would contradict the live
driver. The event pair has equal transaction records and different
return times. These runs illustrate the environment check for this
stimulus. They establish no guarantee over all seeds or schedules.

The SystemC DUT and driver use ordinary mini_matchlib Push and Pop calls.
The monitor samples the physical transfers and checks the actual driver
return and DUT consumption separately in each build.
