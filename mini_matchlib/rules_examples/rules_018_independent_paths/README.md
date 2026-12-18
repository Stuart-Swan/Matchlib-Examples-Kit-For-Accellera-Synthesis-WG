# 018 · Three independent computed input paths

## Document references · 17 December 2026

* Scheduling rules Appendix Q, Q.CT.LogicalInputGroup, Q.CT.InputGroupRepresentation “Finite separate-representation and matching proof,” and the following “Example and rejection scope” with lengths 1, 2 and 3.
* Formal architecture guide §5, “Which word does an internal Pop report?” and “Finite input groups and physical representation,” especially the separate-representation equation for T_sep.

## Run both builds

After sourcing the kit environment, run `./build.sh && ./sim_sc` here.
Repeat with `./build.sh -D__SYNTHESIS__ && ./sim_sc`. Pass a filename
stem to `./sim_sc` to save a VCD. See the [suite notes](../SCHEDULING_EXAMPLES.md).

## Follow the example's three bytes

Each depth-two FIFO feeds an independent path of length 1, 2 or 3 for
a, b or c respectively. On entry to the first register the path forms
L(x) = x & 15. Later registers copy that result. There is no joined
cache. All three terminal ready/valid handshakes must occur together.

| Member | Admitted byte | Terminal byte | First available in flow |
|---|---|---:|---:|
| a | 0xA3 | 3 | 3 |
| b | 0xB5 | 5 | 4 |
| c | 0xC7 | 7 | 5 |

On edge 5, the three logical returns are the original bytes. Only the
three low nibbles reach the physical computation. U receives
(3 + 16 × 5 + 32 × 7) mod 256 = 307 mod 256 = 51, or 0x33.
The dependent Push crosses on edge 6.

In flow the four groups retire on 5, 7, 9 and 11. In late the first
offer of c moves to edge 4. The first two paths must hold their words.
The groups retire on 8, 10, 12 and 14. Both trials produce 51, 51, 84,
165. The first two groups have different admitted bytes and identical
representations. The monitor uses a separate admission ledger for
each channel and checks every occupied register before every edge.

## Arithmetic and observation

The checker enumerates all 256 inputs to each mask and all 4,096 possible
terminal triples. This covers the arithmetic by composition. It also
checks movement, inventory, old operands, reservation and output order
on the two schedules. The logical returns are reconstructed by the
observer. Only the DUT's actual physical registers feed the computation.

Examples 018–020 share the ingress and atomic terminal in
[triple.h](../rules_common/triple.h) and the stimulus and admission
checks in [triple_test.h](../rules_common/triple_test.h). The local
`inspect` function checks this example's physical representation.
