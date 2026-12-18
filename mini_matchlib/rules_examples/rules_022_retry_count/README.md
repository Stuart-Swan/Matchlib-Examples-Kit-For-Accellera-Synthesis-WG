# 022 · Nonblocking retries and a visible failure count

## Document references · 17 December 2026

* Scheduling rules Appendix L, “Why simple retries can still matter,” L.Realization “Checking a poll” and “Using decision alignment as evidence.” See Core.NBDecision, Core.RegSeq and Appendix G, G.NBCF.
* Formal architecture guide §10, “When decision agreement is part of the claim” and “Direct proofs, failed polls and omitted snoops,” especially “Why a retry can matter.”

## Run both builds

After sourcing the kit environment, run `./build.sh && ./sim_sc` here.
Repeat with `./build.sh -D__SYNTHESIS__ && ./sim_sc`. Pass a filename
stem to `./sim_sc` to save a VCD. See the [suite notes](../SCHEDULING_EXAMPLES.md).

## One opportunity per attempt

A writer offers 0x5A and a reader attempts to receive it on a zero-depth
channel. Each attempt is eligible for exactly one edge. The two requests
must overlap to transfer. Both endpoints stop attempting after success.
A set bit in a schedule mask means a real attempt. Bit 0 selects edge 1.

| Trial | Writer edges | Reader edges | Failed writes / reads | Transfer |
|---|---|---|---|---|
| once | 4 | 4 | 0 / 0 | 4 |
| retry | 4 | 2, 3, 4 | 0 / 2 | 4 |
| meet | 2, 4 | 3, 4 | 1 / 1 | 4 |
| apart | 2, 4, 6, 8 | 1, 3, 5, 7 | 4 / 4 | None |

Policy S uses the library's `push_nb` and `pop_nb`. In the default
build the two internal endpoints use explicit pins to keep this link
at capacity zero. The ordinary buffered default methods could accept
a word locally before the peer's attempt. The report channel uses the
normal library methods in both builds.

## Check the same runs at two cuts

Only the two report bytes are retained for the output comparison. The
first is the accepted data and the second is the reader's retry count.
The first three trials have the same data transfer on 4 and the same
first report on 5. Their reports on 6 are 0, 2 and 1 respectively.
A comparison ending on 5 can miss the different failed attempts, even
though the private count later affects the selected output.

The monitor records each side's attempts, misses and success separately.
An idle cycle contributes no failure. The apart trial ends with no
transfer through edge 10 after four attempts per endpoint. It shows a
finite absence of overlap. It makes no unbounded progress claim.
