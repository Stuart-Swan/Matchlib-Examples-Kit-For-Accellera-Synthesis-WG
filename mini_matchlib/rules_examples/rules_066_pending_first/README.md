# 066 · Collect pending calls before taking minima

## Document references · 17 December 2026

* Scheduling rules, Core.5, Core.11–12, Core.14–16(1), Core.OrdFrontSingleton and Core.NBDecision.
* Formal architecture guide §3, “Why collect pending calls before taking minima?” Both rows of the table and the paragraph on the mandatory L3 transfer.

## Run both builds

After sourcing the kit environment, run `./build.sh && ./sim_sc` here.
Repeat with `./build.sh -D__SYNTHESIS__ && ./sim_sc`. Pass a filename
stem to `./sim_sc` to save a VCD. See the [suite notes](../SCHEDULING_EXAMPLES.md).

## What to look for on edge 2

An initial Push of 17 on edge 1 fills A. B is empty. These are uncoupled,
depth-one FIFOs. The measured interval starts with no pending setup work.
Both controllers reach q1, a blocking Push of 42 to A. In the second
trial a one-edge PushNB of 23 to B precedes q1 in the same L1 window.
The q1 payload and control are independent of the poll result.

| Trial | Settled request(s) | Blocking frontier | Blocked | If minima are taken first | L3 transfer |
|---|---|---|---|---|---|
| defer | none | empty | no | yes | none |
| poll | q0 and q1 | q1 | yes | no | q0 |

Without Issue the deferred q1 has no enablement status. The poll has
a request at L2 and gains its realized item at the successful transfer.
It cannot hide q1 or lose its transfer when the block activates. The
deliberately incorrect calculation in `min_first` must disagree exactly
on edge 2. The deferred request issues on edge 3. Both A queues drain
17 on edge 4, accept 42 on edge 5 and deliver 42 on edge 6.

These are explicit Policy L schedules in both port builds. A delta cycle
separates the two request updates in the poll trial. The VCD shows the
settled pins. The controller describes the ordering within the window.
