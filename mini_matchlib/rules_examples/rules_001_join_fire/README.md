# 001 · One JoinFire, two deliveries

Why does the first reader have to wait for the second reader? Run the same
two pairs through the same DUT with both mini_matchlib port configurations.

This example follows the 17 December 2026 scheduling rules, Appendix J,
“Worked JoinFire binding with two outer channels,” and the formal architecture
guide, §4, “Following the pair.” Edge 0 adds the idle-leg check from §11.

## Run

Unzip at the root of the Matchlib Examples Kit. From that root, in Bash,
source the environment and build the bundled SystemC library once.

```bash
source setenvs.sh
sh build_systemc.sh    # skip if the library is already built
cd mini_matchlib/examples/rules_001_join_fire

./build.sh
./sim_sc

./build.sh -D__SYNTHESIS__
./sim_sc
```

Each build replaces `sim_sc`. For a waveform, supply a filename stem to the
current executable, e.g. `./sim_sc policy_s` writes `policy_s.vcd`.
The testbench uses a 1 ns clock. Edge 0 is at 7 ns and edge 1 is at 8 ns.
The simulation checks the handshake groups, the edge sequence, the held
offers, the packed data, both readers' return values and the final drain.
A mismatch or timeout returns a nonzero exit status.

## Read the code

* In `testbench.cpp`, two producer threads use blocking `push()` calls.
  Two reader threads use blocking `pop()` calls. Reader 2 starts one
  cycle later than reader 1. The stimulus is identical in both builds.
* In `dut.h`, `couplers()` drives the handshake equations. The gate is
  open. Each input is ready when the other producer is valid and the
  one-entry slot `d` is empty. The two handshakes admit one pair to `d`.
  Bits 15–8 hold the first word and bits 7–0 hold the second.
* `main()` updates the slots on the rising edge. The fork removes the old
  pair from `d` and fills both output slots together. The output valid
  and data registers are the slots `e1` and `e2`. Each drains independently.
  Both slots must already be empty for the fork to fire. The code uses
  explicit ready/valid/data signals for these atomic operations.
* `monitor()` samples the DUT pins before the edge updates. V/R means
  valid/ready. The output columns show transfers across the DUT boundary.
  The reader threads check the values returned by the API separately.

## What to look for

On edge 0, producer 2 offers 7 alone. The idle input 1 has ready high.
Input 2 has ready low and holds 7. On edge 2 both producers offer the
next pair, but the old pair still occupies `d`. Watch the two input
requests persist through the admission on edge 3.

| Edge | Policy S (`-D__SYNTHESIS__`) | Default throughput-accurate build |
|---|---|---|
| 1 | Join (3,7) | Join (3,7) |
| 2 | Fork (3,7) | Fork (3,7) |
| 3 | Join (4,5) and transfer 3 | Join (4,5) and transfer 3 and 7 |
| 4 | Transfer 7 | Fork (4,5) |
| 5 | Fork (4,5) | Transfer 4 and 5 |
| 6 | Transfer 4 and 5 | Idle |

With Policy S, the transfer of 7 on edge 4 frees the second slot for
edge 5. Only then can the fork move (4,5). Reader 1 gets 4 on edge 6.

In the default build, the input skid buffer on the second reader's side
can accept 7 on edge 3. This frees both DUT output slots one cycle sooner.
The skid storage is outside the three explicit DUT slots. A call returning
and a pin handshake can occur at different times. See Appendix H §3 and
Core.PolicyS-Sim. The macro selects CATAPULT_VIEW for this SystemC run.
The timing comparison covers these two simulations only.
