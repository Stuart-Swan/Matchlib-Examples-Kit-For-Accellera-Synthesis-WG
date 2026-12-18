# 019 · One coupled cache with three logical owners

## Document references · 17 December 2026

* Scheduling rules Appendix Q, “Finite coupled illustration” and “Finite coupled rejection checks” under Q.CT.InputGroupRepresentation. See Q.CT.InputGroupSpine, especially “Spine accounting and admission” and “Spine edge and ownership law.”
* Formal architecture guide §5, “Finite input groups and physical representation,” particularly the joined-cache equation T_ret(K) = f_src.

## Run both builds

After sourcing the kit environment, run `./build.sh && ./sim_sc` here.
Repeat with `./build.sh -D__SYNTHESIS__ && ./sim_sc`. Pass a filename
stem to `./sim_sc` to save a VCD. See the [suite notes](../SCHEDULING_EXAMPLES.md).

## One cache entry carries three charges

Each ingress has depth 2 and an exclusive credit limit of 3. There are
two registered positions for whole triples. Nominal storage is 4 per
channel and the example's standard floor is 2. Each occupied position
contributes one charge to **each** input. At cycle entry an admission
requires both q_i < 2 and A_i = q_i + N < 3, where N counts occupied
positions. Retirement releases credit for a later sample.

The coupled acquisition takes all three old heads or none. It writes
K0 = (L(a) + 16 × L(b) + 32 × L(c)) mod 256, where L selects the low
nibble. The second position copies K0. The terminal fans this one byte
out to all three internal handshake legs and copies it into U at their
joint retirement. The raw logical returns come from the monitor's
[admission ledger](../rules_common/triple_test.h).

## Three trials

| Trial | Stimulus | Expected group retirement edges |
|---|---|---|
| counts | Admit two triples on 1 and 3, issue first group on 5 | 5, 7 |
| pressure | Continuous supply, hold output on 5 | 4, 7, 9, 11, 13, 15 |
| missing | Delay the second c offer until edge 7 | 4, 10, 12, 14 |

In counts the first triple has reached position 1 by the start of
edge 4. Joint capture enters empty position 0. Each q_i goes from 1 to
0 and N from 1 to 2. A_i stays at 2. No credit is released.

In pressure the old inventory on edge 4 is 3 even though each FIFO
has a free entry. Retirement, movement and acquisition all occur, but
the next producer words first enter on 5. In missing the absence of
the second c word prevents acquisition on 3. The older group still
moves on 3 and retires on 4.

The actual join function is checked on all 16,777,216 byte triples.
The first two tuples give 0x33 despite having different source bytes.
The [shared terminal](../rules_common/triple.h) consumes the physical
cache. Its request and occupancy remain independent of the observer.
