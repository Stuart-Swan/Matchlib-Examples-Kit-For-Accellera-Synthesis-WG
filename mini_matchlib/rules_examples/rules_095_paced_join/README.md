# 095 · Latency stress on an atomic join

**Supplemental experiment.** The test and timing choices below extend the cited rules.

## Document references · 17 December 2026

* Scheduling rules Appendix L, “Stress Testing Pre-HLS Models for Latency Robustness”, Core.TransferLaw, B.CT.Joint and B.CT.Guard.
* Formal architecture guide §9, “Interactions that need a joint proof” and “What the head proves”, and §10 on legal delay of a new request versus masking a request already present. Compare [084 · Joint permission sweep](../rules_084_joint_windows/README.md).

## Run both builds

After sourcing the kit environment, run `./build.sh && ./sim_sc` here.
Repeat with `./build.sh -D__SYNTHESIS__ && ./sim_sc`. Pass a filename
stem to `./sim_sc` to save a VCD. See the [suite notes](../SCHEDULING_EXAMPLES.md).

## Experiment

Two rendezvous inputs supply 64 pairs. Pair k packs the low eight bits
of 13 + 9k above the byte 0xA5 XOR k. Ready for each member requires the
other valid and a result register empty at cycle entry. A full register
blocks both inputs through the delivery edge. Both builds use explicit
ready, valid and data signals.

The testbench uses the kit's `pacer_v2` from `connections_rand_stall.h`
directly before starting new offers on each input and the sink. It never
withdraws an outstanding offer or suppresses a completed handshake.
The first left offer waits two clocks and the first sink offer waits five
to ensure an asymmetric arrival and output stall. Subsequent gaps use
up to four pacer decisions with start and hold parameters 0.52 and 0.68.

The baseline has no gaps. The paced and replay instances use identical
stream names for each corresponding generator and separate names across
the three drivers. Each instance must deliver all packets in order.
Replay must also reproduce every driver offer at every sampled edge.
There is no requirement that the baseline and paced cycle numbers agree.

## Reproduce the seed sweep

After each build, run this Bash loop in this directory.

```bash
for seed in {0..63}; do
  NVHLS_RAND_SEED="$seed" ./sim_sc || exit 1
done
```

For one waveform, run `NVHLS_RAND_SEED=17 ./sim_sc seed17`. The header
uses the runtime library's string hash. Exact timings can vary with
the toolchain. In this kit the unstalled last transfer was on edge 128.
Across seeds 0–63 the paced last transfer ranged from 206 to 252 in
each build. Seed 0 produced 104 edges with one input valid, 36 cycles
of output backpressure and the last transfer on edge 249.

The test checks protocol persistence, packet order and bounded drain.
It is a finite stress campaign. Passing these seeds cannot establish
general latency robustness or a fairness property.
