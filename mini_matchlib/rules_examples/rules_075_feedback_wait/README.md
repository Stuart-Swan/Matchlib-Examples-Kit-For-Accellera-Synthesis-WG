# 075 · Circular backpressure and an independent acceptance

## Document references · 17 December 2026

* Scheduling rules Appendix N, “Circular back-pressure loops with no escape”, Lemma B3 and K.CT.Completion. See also Core.PolicyS-Sim and Appendix H §3.
* Formal architecture guide §1, limits of required-workload completion after the guarantees table, and §8, “Exposure, service and the theorem”. See §11, BF1 on storage completeness.

## Run both builds

After sourcing the kit environment, run `./build.sh && ./sim_sc` here.
Repeat with `./build.sh -D__SYNTHESIS__ && ./sim_sc`. Pass a filename
stem to `./sim_sc` to save a VCD. See the [suite notes](../SCHEDULING_EXAMPLES.md).

## Two stations, two directions

A sends 10 then 11 to B. B sends 20 then 21 to A. Each station uses
two ordinary blocking Push calls followed by two Pop calls. Both
queues start empty. In small each has one entry. In extra only A to B
has two. An independent sender and receiver exchange 77. Take that
one acceptance as the required workload R in this illustration.

Both first Pushes commit on edge 1. The table reports physical queue
transfers. A to B reads are B's receipts, and conversely.

| Build and trial | Second Push A, B | A to B reads | B to A reads | Acceptance of 77 |
|---|---|---|---|---|
| default, small | 3, 3 | 2, 4 | 2, 4 | 3 |
| default, extra | 2, 3 | 2, 3 | 2, 4 | 3 |
| Policy S, small | neither | none | none | 3 |
| Policy S, extra | 2, 4 | 5, 6 | 3, 5 | 3 |

In the small Policy S trial, edges 2–10 repeat the same obstruction.
Both queues are full, both second offers are present, and neither
station can reach its first Pop until its own second Push returns.
With these equations and no reset or outside intervention the state
repeats. Each FIFO lacks the complementary Pop request. There is
no enabled transfer for a fairness rule to force. In extra, A's
second word fits and A can take 20, freeing space for B's second word.

In the default build both Push calls at each station have returned
by the end of edge 1. The second offers still await physical acceptance.
The reader pins can drain both first words on edge 2. The test checks
API returns and handshakes separately. The kit's port behavior matters
here. Policy S itself specifies an Issue discipline.

The unrelated acceptance on edge 3 says nothing about completion of
the ring. Enlarging R to include its four receipts changes the claim.
The test illustrates the distinction for these runs. It does not
establish the general K.CT premises. A zero second-Push edge in the
console means that transfer did not occur through edge 10.
