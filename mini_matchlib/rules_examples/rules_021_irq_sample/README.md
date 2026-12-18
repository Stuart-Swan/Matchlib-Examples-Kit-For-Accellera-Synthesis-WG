# 021 · Interrupt priority at a service opportunity

## Document references · 17 December 2026

* Scheduling rules Appendix L, “An interrupt controller samples two requests,” L.1(a) “Independent search,” L.Noninterference and L.Realization.
* Formal architecture guide §10, “Finding a matching source run,” “What the sensitive logic actually saw” and “Three checks for a history match.”

## Run both builds

After sourcing the kit environment, run `./build.sh && ./sim_sc` here.
Repeat with `./build.sh -D__SYNTHESIS__ && ./sim_sc`. Pass a filename
stem to `./sim_sc` to save a VCD. See the [suite notes](../SCHEDULING_EXAMPLES.md).

## Hold the target fixed and vary the upstream issue

A message with value 0xA1 causes an adapter to assert IRQ_a. IRQ_b
is already pending from edge 2. Each level persists until its grant
acknowledges it. The first service opportunity is edge 4 and the second
is edge 8. A has fixed priority. The controller never receives a recorded
winner as an input.

These are independent SystemC instances. The first is the timing target
in the rules' narrative. The allowed source trials may issue the message
on edge 3 or 4. The observation through the first service opportunity
retains that grant, identified by epoch and opportunity. The monitor
separately records both inputs, including inactive ones, and checks the
acknowledgments. It compares the controller pins with the actual requests.

| Trial | Token transfer | Actual (A,B) on 4 | Sampled (A,B) on 4 | First grant | Verdict |
|---|---:|---|---|---|---|
| target | 5 | (0,1) | (0,1) | B | Reference |
| early | 3 | (1,1) | (1,1) | A | Legal mismatch |
| delayed | 4 | (0,1) | (0,1) | B | Legal match |
| masked | 3 | (1,1) | (0,1) | B | Reject |

The registered adapter update on edge 4 is too late for the controller's
sample on that edge. In every trial the real B assertion precedes the
real A assertion. Their rising-edge order alone cannot predict the
grant. The masked control hides an existing request at the sampling
point. Its apparent match fails the source legality check.

The second grant is checked independently. A first-grant comparison
alone does not establish what will happen at the next opportunity.
The numerical edges and byte are testbench choices. This is a finite
test of the replay reasoning with SystemC on both sides.
