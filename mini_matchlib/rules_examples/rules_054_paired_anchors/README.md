# 054 · Two configuration keys at one paired anchor

## Document references · 17 December 2026

* Scheduling rules Appendix R.6, “Paired synchronization check.” See Core.AnchorConfigObservation CO1, Core.RegisteredResetBatch RBP3(a), Core.SyncProtocol SP2–SP3 and Core.17.
* Formal architecture guide §3, “Scheduling and request attribution,” especially “Paired synchronization,” and §5, “What survives an affecting reset,” on independent and paired reader anchors.

## Run both builds

After sourcing the kit environment, run `./build.sh && ./sim_sc` here.
Repeat with `./build.sh -D__SYNTHESIS__ && ./sim_sc`. Pass a filename
stem to `./sim_sc` to save a VCD. See the [suite notes](../SCHEDULING_EXAMPLES.md).

## Group membership and comparison cuts

P and Q use the same stable cfg pin, fixed at 7. Each owns a separate
CO1 key. The first selected synchronization is the designated anchor
for each reader. The setup delays model local timing before the offer. Both consume the pin one edge later. In the two paired runs
a second transaction provides another pair of dynamic identities for
the mismatch test. There is no dynamic reset in this example.

| Trial | Initial anchors | Keys | Initial groups | Second barrier |
|---|---|---:|---:|---|
| unary | Independent waits on 6 | 2 | 2 | None |
| early | Paired on 6 | 2 | 1 | 8 |
| late | Paired on 9 | 2 | 1 | 11 |

In both paired runs P offers valid from edge 4 until Q offers ready.
The test checks the full duration, the handshake and both endpoint
completions. It compares only the selected synchronization and CO1
inventory. The two entries in unary are enumerated in P, Q order for
comparison. Their shared timestamp creates no ordering.

## Checks on the observed transactions

The two paired histories differ through edge 6. Comparing early through
6 with late through 9 succeeds. The complete two-pair histories also
match. The comparator rejects a copy with Q's partner identities
exchanged, despite identical endpoint counts. It rejects a half-pair
even when compared to itself. Those malformed copies are testbench
controls. The checks exercise the paired part of matching without
claiming the full Core.17 relation.
