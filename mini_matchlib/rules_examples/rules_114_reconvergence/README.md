# 114 · Rejoining unequal paths under backpressure

## Document references · 17 December 2026

* Scheduling rules, Core.TransferLaw, Core.IC, E4, BF4 and J.ProofUnitConstructionSupport CS1 on retaining occurrence identity. See the Appendix J JoinFire and ForkABC examples for the underlying atomic operations.
* Formal architecture guide §§3, 4 and 11 on atomic handshakes, item order and internal movement. This supplemental reconvergence test extends [095](../rules_095_paced_join/README.md).

## Run both builds

After sourcing the kit environment, run `./build.sh && ./sim_sc` here.
Repeat with `./build.sh -D__SYNTHESIS__ && ./sim_sc`. Pass a filename
stem to `./sim_sc` to save a VCD. See the [suite notes](../SCHEDULING_EXAMPLES.md).

## Check identity even with repeated data

One ordinary Push stream sends 64 words tagged 1 through 64. Each
adjacent pair has equal input bytes. Each accepted word goes into
both paths. A one-edge computation queues x+1 in an eight-entry FIFO.
A five-stage pipeline carries 3x+5. Arithmetic wraps at eight bits. The
pipeline holds when its tail cannot retire. At the join both outputs
and the downstream pair transfer together. Their ready, valid and
data equations are explicit in both builds.

For every prefix the number accepted minus the number joined equals
both the short FIFO count and the number of occupied long stages.
Five words overlap. A blocked result must hold both complete tokens.
The output packs the short tag and byte above the long tag and byte.

| Trial | Expected behavior |
|---|---|
| base | 64 successive pairs on edges 6 through 69 |
| paced | Sink waits ten clocks initially, then inserts bounded pseudorandom gaps |
| repeat | Same pacer name and seed reproduce every paced transfer |
| wrong | Replay the preceding short token at occurrence 18. Require the first mismatched tags to be (17,18) |

The faulty run matches the entire byte sequence and transfer timing.
Only the occurrence check detects the substituted record. This is a
concrete pipeline experiment. It makes no general qualification claim
for arbitrary fork and join networks.

The kit's connections_rand_stall.h supplies the testbench pacer. After
each build, this optional Bash loop repeats the 64-seed check.

```bash
for seed in {0..63}; do NVHLS_RAND_SEED=$seed ./sim_sc || break; done
```

With seed 0 here, the paced stream encountered 79 stalled output edges
and finished on edge 148. Check replay within a build environment since
the library derives the seed in part from a name hash.
