# SystemC scheduling examples · Bundle 25

Each example includes a DUT, a checking testbench, a local README with the
document passages and predictions, and build and cleanup scripts. Examples
002–120 use shared headers in `rules_common/`. Keep the directories together.
The archive contains source and instructions only.

## Run all 120 examples

Extract at the root of the Matchlib Examples Kit. Use Bash at that root.

```bash
source setenvs.sh
sh build_systemc.sh       # once, if SystemC has not yet been built
cd mini_matchlib/examples
./run_scheduling_examples.sh
```

Add `--trace` to the last command to write `trace_default.vcd` and
`trace_policy_s.vcd` inside each example. Each simulation has a finite
bound and returns a nonzero status for an unexpected result. A successful
run ends with `All 240 scheduling simulations passed.` The script stops
on the first unexpected failure.

To inspect one case, change into its directory and run either pair.

```bash
./build.sh && ./sim_sc
./build.sh -D__SYNTHESIS__ && ./sim_sc
```

Each build replaces `sim_sc`. An optional filename stem after `./sim_sc`
enables VCD output. The local `clean.sh` removes that executable and the two
standard suite waveform files. If the kit headers are elsewhere, set
`MINI_MATCHLIB_INCLUDE` to the absolute path of `mini_matchlib/include`.

## What the tests check

| Example | Find it in the rules | Guide | Check |
|---|---|---|---|
| [001 · JoinFire](rules_001_join_fire/README.md) | Appendix J, worked JoinFire binding | §§3, 4, 11 | One packed admission, atomic fork and two deliveries. The second fork shifts by one edge with the reader skid. |
| [002 · MoveAB](rules_002_move_ab/README.md) | Appendix J, MoveAB, and R.6 | §2 | The internal move preserves the outer occupancy. Test both one- and two-entry ingress. |
| [003 · Atomic Pop](rules_003_atomic_pop/README.md) | B.CT.Capture, B.CT.Joint, Q.CT.Groups | §9 | A late Push on edge 5 permits joint retirement on edge 6. A closed guard delays both reads. |
| [004 · Blocked reset](rules_004_blocked_reset/README.md) | J.BlockedPipelineReset | §5 | Check the serial table through RESET on edge 7 and distinguish the eager run. |
| [005 · Poll arbiter](rules_005_poll_arbiter/README.md) | Appendix L, non-blocking arbiter | §10 | Reproduce all four rows. Detect the illegal mask even though the winner matches. |
| [006 · Same-edge sync](rules_006_sync_offer/README.md) | Core.SyncProtocol, E5 | §3 | A prepared sync may commit with the Push or stay offered to a delayed peer. |
| [007 · Registered sample](rules_007_r2c_sample/README.md) | J.R2CEdgeSample | §5 | Compare observation slices and deliver the retained sum despite a register update. |
| [008 · Frozen replacement](rules_008_frozen_shift/README.md) | Q.CT.InputStagingResidue | §§2, 4, 12 | Check all four simultaneous actions and project the observed order to the four-entry FIFO graph. |
| [009 · Lazy atomic pair](rules_009_lazy_pair/README.md) | K.CT.LazySimulation.Example | §8 | Compare two optional staging locations and a plain one-entry FIFO under one group demand. |
| [010 · Protected continuation](rules_010_lazy_extension/README.md) | K.CT.LazySourceExtension | §8 | Check a compulsory move after acceptance, then move it onto the acceptance edge and require rejection. |
| [011 · Blocked frontier](rules_011_frontier/README.md) | Core.14–16, release timing | §3 | Check activation, persistence and the next launch window even when valid stays high. |
| [012 · Frame gate](rules_012_frame_gate/README.md) | Core.16(7), Q.1(e), BF3 | §§3, 11 | Check the shared ready contributions at reach, while idle, through commit and on reopening. |
| [013 · Conditional Read](rules_013_conditional_read/README.md) | Core.5, CO1, J.StableRead-Reduction | §5 | Compare true, false and pending continuations from one initial binding with their substituted forms. |
| [014 · Paired anchor](rules_014_anchor_pair/README.md) | J.AnchorBatchPair, R2/E2 | §5 | Check last Write, settled sample, old operands, configuration update and retained value through two stalls. |
| [015 · Staggered group](rules_015_staggered_group/README.md) | K.CT.StaggeredDemandCertificate, Q.CT.StaggeredInputGroupSpine | §8 | Acquire three members at distinct positions. Check atomic retirement and the two release supports. |
| [016 · Single result slot](rules_016_single_result/README.md) | Q.CT.LogicalPair, single reserved-empty U | §5 | Retire (250, 9) together and check the earliest next group under flow and stalls. |
| [017 · Paired pipeline rate](rules_017_pair_rate/README.md) | Appendix Q, paired Pops at stage 3, Push at stage 4 | §§5, 9 | Measure the rate with one- and two-entry ingress FIFOs and backpressure. |
| [018 · Independent paths](rules_018_independent_paths/README.md) | Q.CT.InputGroupRepresentation, separate mode | §5 | Follow three low nibbles along paths of lengths 1, 2 and 3. Check the keyed logical returns. |
| [019 · Coupled cache](rules_019_coupled_cache/README.md) | Q.CT.InputGroupSpine, finite coupled illustration | §5 | Check old credit and a shared one-byte representation with three logical owners. |
| [020 · Staggered cache](rules_020_staggered_cache/README.md) | Q.CT.StaggeredInputGroupSpine, finite staggered illustration | §5 | Reproduce 3, 83, 51 and the simultaneous moves of groups 4, 5 and 6. |
| [021 · Interrupt sample](rules_021_irq_sample/README.md) | Appendix L, interrupt controller and L.1(a) | §10 | Check inactive requests and distinguish a permitted upstream delay from a masked request. |
| [022 · Retry count](rules_022_retry_count/README.md) | Appendix L, simple retries and decision alignment | §10 | Compare zero-depth attempts and follow failed polls into a later output. |
| [023 · Recorder backlog](rules_023_recorder/README.md) | Appendix L, online replay and record integrity | §10 | Check outstanding inventory, overflow, record identity and wrap on a shared stream. |
| [024 · Joint choices](rules_024_joint_choices/README.md) | L.JointOptionality-Positive and -Negative | §10 | Exhaust the two binary choices in both designs and compare every tagged FIFO prefix. |
| [025 · Covering cuts](rules_025_covering_cuts/README.md) | J.CoveringCutSafety, J.IdealPrefixClosed, Appendix L | §§5, 6 | Check exact matches and whole-group subsets. Reproduce the eight-versus-six ideal count. |
| [026 · Poll before a wait](rules_026_poll_wait/README.md) | R.6, Core.SyncFenceOrder, E5 | §2 | Enumerate the four, three and two ideals for a success, a blocking transfer and a miss. Include a same-edge blocking tie. |
| [027 · Hidden paired barrier](rules_027_paired_order/README.md) | R.6, Appendix G, E4 and E5 | §2 | Hide the paired group after computing paths. Compare independent channels with a peer consuming the same FIFO word. |
| [028 · Split memory effects](rules_028_memory_fence/README.md) | R.6, Core.MemSyncOrder | §5 | Test open prefixes, split stores and loads, a merged transaction and a diagnostic copy on two observation granularities. |
| [029 · Memory and reset](rules_029_memory_reset/README.md) | R.6, SP4, SP6, RW4 | §5 | Compare reset-only and eligible edges, missing effects and new epochs for paired and unary synchronization. |
| [030 · FIFO order](rules_030_fifo_order/README.md) | S.5, E4, J.RequiredOrderBasis, Appendix K | §2 | Compare one and two entries, including an interior tie, a delayed reader and the g=1 witness prerequisite. |
| [031 · Write paths](rules_031_write_paths/README.md) | RULE 1, R2/E2 | §5 | Compare one Write before a branch with two single-site Writes. Detect both a late Write and a duplicated one. |
| [032 · Configuration anchors](rules_032_config_anchors/README.md) | S.5, J.AnchorDirectInputLift, CO2–CO4 | §5 | Retain 3, 7 and 7 at distinct anchors. Compare a modeled writer, an external update and a configuration record with no later use. |
| [033 · Configured loop](rules_033_config_loop/README.md) | Appendix J, Configuration examples, CVG1–CVG2 | §§5, 11 | Check count and mask for empty, stalled, bypass and data paths. Detect a changed pin through its use and output. |
| [034 · Pending Write at reset](rules_034_pending_reset/README.md) | Pending Writes and reset, SP4, RW4–RW5 | §5 | Check the sampled value and ending history for an open prefix, cancellation, completion and unrelated reset. |
| [035 · Reset disposal](rules_035_reset_disposal/README.md) | Appendix J, Reset disposal and projected properties | §§5, 12 | Compare two priorities on a full shift, account for every word and check the projection after hiding reset. |
| [036 · Computation-only edge](rules_036_compute_edge/README.md) | R.6, B.OF.Complete, K.CT.ClockRefinement | §9 | Separate an idle edge from a registered computation. Compare old-done and same-edge advance. |
| [037 · Old operands](rules_037_frozen_updates/README.md) | R.6, B.CT.Capture, K.CT.HoldingRelation | §9 | Check two simultaneous updates, reserved slots, credit release and replacement ownership. |
| [038 · Drainage](rules_038_drainage/README.md) | R.6, B.OF.Drain, B.OF.Upstream, Core.16 | §§3, 9 | Follow X and Y through optional compression, a blocked input and restart. Detect an illegal reach and a global stall. |
| [039 · Entry under service](rules_039_entry_service/README.md) | R.6, B.OF.Entry, B.OF.Service | §§3, 9 | Check the launch window after residual work drains and after an interruption. |
| [040 · Request service](rules_040_request_service/README.md) | B.OF.Request, B.CT.Control, Core.10, Core.IC | §§3, 9 | Compare two fixed gated-request mappings, a missing request and a request held against a full FIFO. |
| [041 · Both requests present](rules_041_fifo_discharge/README.md) | Lemma B3, E4, Core.IC, Appendix N | §8 | Check empty, full, interior and rendezvous edges, plus two one-cycle attempts. |
| [042 · Start after data](rules_042_lazy_start/README.md) | K.CT.LazySimulation.Example, K.CT.LazyInventory | §8 | Measure usable inventory and show how a start message can wait behind a blocked data Push. |
| [043 · Same-edge slack](rules_043_lazy_slack/README.md) | K.CT.LazySlack, K.CT.LazyRank | §8 | Classify from old occupancy, test one credit and catch an earlier unsupported mandatory move. |
| [044 · Pair release](rules_044_pair_release/README.md) | K.CT.StaggeredARelease, K.CT.StaggeredDemandCertificate | §8 | Reproduce the floor cycle, then compare staggered and joint acquisition with explicit atomic retirement. |
| [045 · Trailing Pop](rules_045_witness_tail/README.md) | K.CT.ProgressScope, K.CT.FullWitnessCompletion | §8 | Keep testbench acceptance fixed and vary later retirement, service duration and reset protection. |
| [046 · Failed poll at settlement](rules_046_poll_placement/README.md) | S.3, Core.4, ERB2 | §5 | Locate the failed decision and the emission with and without an independent transfer. |
| [047 · Projection and rebinding](rules_047_rebinding/README.md) | J.R2CEdgeSample, ERB2, J.R2CSuccession | §5 | Compare the cut after a transfer and the next cycle origin. |
| [048 · Partial reset](rules_048_partial_reset/README.md) | S.3, G.R2CResetLedger, RW4 | §5 | Check ending, hold and restart in two islands and enumerate the joint order. |
| [049 · Stateful sampler](rules_049_sampler/README.md) | R.6, Appendix G, S.3 | §5 | Keep real sampling and environment history fixed across four observation choices. |
| [050 · Retry stretches](rules_050_retry_bound/README.md) | B4, R.6, E5 | §3 | Count failed decisions when a unary wait is selected, omitted or projected away. |
| [051 · Reset and PopNB](rules_051_reset_poll/README.md) | S.3, Core.NBDecision, RBP1, FB1 | §§5, 7 | Distinguish a completed false result from an unperformed, canceled attempt. |
| [052 · Interrupted restart](rules_052_restart/README.md) | S.3, RBP0–RBP2, FB1–FB2 | §§5, 7 | Count actual RESET occurrences and require START only when user code begins. |
| [053 · Shared configuration](rules_053_shared_config/README.md) | RBP3(a), CO1, J.ResetConfigurationEpoch | §§5, 7 | Check overlapping reader obligations throughout a partial reset. |
| [054 · Paired anchors](rules_054_paired_anchors/README.md) | R.6, Core.17, CO1, Core.SyncProtocol | §§3, 5 | Compare separate and paired reader keys, timing shifts and invalid partner matches. |
| [055 · Configuration retention](rules_055_retained_config/README.md) | S.3, RBP3(b), G.R2CResetLedger | §§5, 7 | Check retention and renewal alongside a repeated parity observation across reset. |
| [056 · Cycle buckets](rules_056_cycle_buckets/README.md) | S.5, Core.3, B1 | §§1, 2 | Compare two permitted scheduling choices with identical output values and different transfer cycles. |
| [057 · Same-cycle Issue cuts](rules_057_issue_cuts/README.md) | R.6, S.5, R4, E3 | §§2, 3 | Distinguish two separate Issues from one batch and retain a failed poll in Issue order. |
| [058 · Request handoff](rules_058_handoff/README.md) | Appendix C, Core.IC, E5 | §3 | Check call ownership across a same-edge sync and a continuously asserted request. |
| [059 · JoinFire polls](rules_059_join_polls/README.md) | J.ElaboratedNBDecisionBinding, S.6 | §§3, 4 | Check idle readiness, the old slot and mixed blocking and non-blocking participants. |
| [060 · One-way handshakes](rules_060_one_way/README.md) | Appendices E and G | §3 | Check distinct equal samples and a lost acceptance or supply on the second edge. |
| [061 · Request gating](rules_061_gate_binding/README.md) | Core.10 GQ1/GQ2, Core.IC | §§3, 10 | Check which request must persist when an external gate closes. |
| [062 · Open fence](rules_062_open_fence/README.md) | R.6, S.5, E5 | §3 | Test an open prefix, cancellation and the first Issue after a hidden unary synchronization. |
| [063 · First offer](rules_063_offer_preparation/README.md) | R.6, Core.16(5), SP1–SP3 | §3 | Detect prohibited new preparation and distinguish old space from an arbitration grant. |
| [064 · Protected access](rules_064_protected_access/README.md) | R.6, B.CT.Sync, Q.CT.Epoch | §§9, 11 | Check access at sync reach and first offer, including a reached but unissued target. |
| [065 · Joint commit](rules_065_joint_allocation/README.md) | R.6, BF3, Q.1(e), Core.16(7) | §§3, 9, 11 | Test the two ready contributions and the old allocation on the committing edge. |
| [066 · Pending calls](rules_066_pending_first/README.md) | Core.5, Core.14–16, Core.NBDecision | §3 | Compare a deferred Push with an issued Push behind a successful poll. Check both errors from taking minima first. |
| [067 · Younger completion](rules_067_younger_completion/README.md) | Core.16(3), Core.16(5), R.6 | §3 | Complete a younger Push during a block and check the value and writer used by older work. |
| [068 · Private candidate](rules_068_private_candidate/README.md) | Core.16, RBP1, R.6 | §3 | Reuse a private FIFO-head result and reject stale reuse across reset even with identical output. |
| [069 · Issue offsets](rules_069_issue_offsets/README.md) | E3, Core.IC(4), B.CT.EndpointOrder | §9 | Check offsets 0 and 2 at II 2 and 3 on distinct and shared scalar ports. |
| [070 · Split pair](rules_070_split_pair/README.md) | B.CT.FIFO, B.CT.Capture, B.CT.Joint | §9 | Capture A locally, retire A and B together and keep credit charged until retirement. |
| [071 · Priority service](rules_071_priority_service/README.md) | Appendix N, B2, Core.TransferLaw | §§3, 8 | Compare rotating, bounded-burst and fixed priority under continuous and intermittent low eligibility. |
| [072 · Driver polling](rules_072_driver_poll/README.md) | Appendix N, Lemma B3, Appendix H §3 | §§8, 11 | Distinguish software service from a FIFO read into a skid slot, even when the driver never polls. |
| [073 · FIFO violations](rules_073_fifo_violations/README.md) | Appendix N, TL2–TL3, E4 | §§3, 8 | Detect empty fall-through, full replacement and a Pop lost after handshake. |
| [074 · Stalled offer](rules_074_stalled_offer/README.md) | Appendix N, Core.IC(1), RW2 | §§3, 5 | Compare withdrawal and reset cancellation. Check the byte and owner throughout backpressure. |
| [075 · Feedback wait](rules_075_feedback_wait/README.md) | Appendix N, Core.PolicyS-Sim, Appendix H §3 | §§1, 8, 11 | Compare two feedback capacities and two port builds. Track independent acceptance during a closed wait. |
| [076 · Finite carrier](rules_076_finite_carrier/README.md) | R.6, J.RefProjCoverOn, J.SafeTransfer-HistCovOn[3b] | §6 | Pause after x and resume through y. Test the short carrier against both domains. |
| [077 · Revised cuts](rules_077_revised_cuts/README.md) | Appendix L, J.CoveringCutSafety | §6 | Match at 100 after an unsuccessful search at 120. Check all original targets and a corrupt byte. |
| [078 · Silent tail](rules_078_silent_tail/README.md) | Core.CycleResult, J.CoveringCutSafety, RW2 | §§2, 6 | An erased move keeps the outer history. A silent reset changes it. |
| [079 · Edge scoreboard](rules_079_edge_scoreboard/README.md) | Appendix J, monitor contract | §§2, 6 | Merge both logger orders. Separate a spurious within-edge failure from a real bad prefix. |
| [080 · Reactive seed](rules_080_reactive_seed/README.md) | J.ProcessEnvClass, J.EnvironmentContract, Appendix L | §§6, 10 | With equal random draws and grants, a deadline can change the driver's next command. |
| [081 · Repeated Read](rules_081_repeated_read/README.md) | Core.5, R.6, RULE 1 | §5 | The same output can hide zero evaluations or two uses of one signal binding. |
| [082 · Same-edge ordering](rules_082_cycle_rank/README.md) | J.StandardCycleRank, E5, RW4 | §§2, 5 | A message and sync can commit on the same edge while retaining their required order. |
| [083 · Alternating result slots](rules_083_alternating_slots/README.md) | Q.CT.LogicalPair, E3 | §5 | Two slots sustain one pair per cycle until downstream pressure exhausts available reservations. |
| [084 · Joint permission sweep](rules_084_joint_windows/README.md) | B.CT.Guard, B.CT.Joint | §9 | Supplemental. Separate grants may never overlap in a four-edge window. |
| [085 · Reset after prefetch](rules_085_skid_restart/README.md) | Appendix H §3, Core.RegisteredResetBatch | §§5, 11 | Supplemental. Track which storage loses the old byte, even if the next byte has the same value. |
| [086 · Read across Pop](rules_086_pop_read/README.md) | RULE 1, Core.5, R2/E2 | §5 | A changing pin after a blocking Pop can give 27 when the anchor requires 15. |
| [087 · Rolled signal loop](rules_087_rolled_signal/README.md) | RULE 2, R2/E2 | §5 | Compare ten evaluations at one anchor with ten actual waits and two incorrect implementations. |
| [088 · Hidden commit](rules_088_hidden_commit/README.md) | Core.ImplIssueOrder, Core.SyncFenceOrder, E3–E5 | §§2, 3, 11 | Follow the earlier request through a later call's completion, a sync and projection. |
| [089 · Preparation grant](rules_089_preparation_grant/README.md) | J.OrdinaryLocalEvidence, J.OrdinaryGlue, C0/C4 | §4 | Two individually possible steps may compete before either issues a request. |
| [090 · Resource reuse](rules_090_reuse_ack/README.md) | Unidirectional message passing, Appendix H §3 | §§2, 3, 8, 11 | Supplemental. Compare immediate reuse, a fixed delay and a tagged acknowledgment. |
| [091 · Image configuration](rules_091_image_sync/README.md) | Direct Inputs, Core.SyncProtocol, Core.16(7) | §§3, 5, 11 | Process three images including an empty one. Keep future pixels out until the sync completes. |
| [092 · Two independent Pushes](rules_092_two_pushes/README.md) | K.CT.Facts, Agreement, Witness | §§7, 8, 11 | Distinguish the timing of a serial workload witness from the same-edge source match. |
| [093 · Service modes](rules_093_service_modes/README.md) | M.7a, K.CT.QualifiedExecution | §§8, 11 | Two service assumptions can each be realizable while their conjunction is impossible. |
| [094 · Issue reversal](rules_094_issue_reversal/README.md) | Relaxed scheduling, E3, Core.PolicyS-Sim | §§2, 3 | Supplemental. Reverse one process's calls to create a closed wait. Then change the source to test overlap. |
| [095 · Paced join](rules_095_paced_join/README.md) | Appendix L, Core.TransferLaw, B.CT.Joint | §§9, 10 | Supplemental. Vary input and sink timing, replay each seed and verify the ordered 64-packet stream. |
| [096 · Second-edge signal](rules_096_signal_edges/README.md) | RTL synthesis analogy, RULE 1, R2/E2 | §5 | Sample 15 on edge 2 even if a new assignment starts there. |
| [097 · After acceptance](rules_097_after_acceptance/README.md) | R.6, FW2, FW3 | §§8, 11 | Stop the recording, end the test, lose a reader, miss the response or miss its trigger. |
| [098 · Watchdog expiry](rules_098_watchdog/README.md) | Appendix L, Core.DeclaredTerminal | §10 | Separate an unresolved search from a missed bound and a complete exclusion. |
| [099 · Signal transactor](rules_099_fixed_response/README.md) | Appendices D–F | §§3, 10 | Supplemental. A one-edge bus error survives an exact match of message transfer edges and data. |
| [100 · Nonblocking windows](rules_100_nb_windows/README.md) | Core.10a, Core.NBDecision, Appendix H §3 | §§3, 8, 11 | Supplemental. Sweep all four-slot writer and reader masks using ordinary library calls and count pin transfers separately. |
| [101 · Mixed group](rules_101_mixed_group/README.md) | B.CT.Joint, B.CT.Compatibility | §9 | Distinguish a prior FIFO capture from a same-edge bypass at rendezvous retirement. |
| [102 · Shared memory](rules_102_shared_memory/README.md) | Core.MemLowering, Core.MemFaithful | §5 | Detect a stale read with correct synchronization and an unchanged low-bit result. |
| [103 · Memory stall](rules_103_memory_stall/README.md) | Core.MemProfile MP5 | §5 | Compare every prefix while another process continues to emit words. |
| [104 · Dependent polls](rules_104_nb_cascade/README.md) | Core.RegSeq, L.4 | §§3, 10 | Compare same-Horizon fallback, registered fallback and an atomic priority decision. |
| [105 · Independent anchors](rules_105_anchor_order/README.md) | S.5, O4, R2/E2 | §5 | Reorder two completion descriptors with and without a completing writer and superseded Writes. |
| [106 · Chair factory](rules_106_factory/README.md) | Appendix A, E3, E4 | §§2, 3 | Check all four timetables, including the unreachable reverse-order completions. |
| [107 · Update request](rules_107_update_request/README.md) | Direct Inputs, Core.SyncProtocol | §§3, 5 | Compare a request, a protected offer and a pin change while the old job remains active. |
| [108 · Coupled FIFO](rules_108_coupled_fifo/README.md) | S.5, O2, C3 | §4 | Commute two frozen queue actions and test availability with and without a permit. |
| [109 · Settling agreement](rules_109_settle_agreement/README.md) | Core.SettleRootAgreement, SR1–SR3 | §3 | Supplemental. Sweep 16 input masks and separate a changed root from a changed equation. |
| [110 · Reach bounds](rules_110_reach_bounds/README.md) | Core.16(7), M.7a BF3, S.6 | §11 | Check both reach bounds and every pre-offer sample, including an open prefix. |
| [111 · Branch evidence](rules_111_branch_evidence/README.md) | K.CT.CtrlSupport, Closure, Alignment | §8 | Check positive and negative decisions and reject borrowed evidence for equal bytes. |
| [112 · Capacity sweep](rules_112_capacity_sweep/README.md) | Appendix N, Appendix H §3, E4 | §§8, 11 | Find the minimum depth for a four-word burst with optional staging and reader prefetch. |
| [113 · Shared bank](rules_113_bank_conflict/README.md) | B.CT.Joint, B.CT.Guard, K.CT.JointLemma | §§3, 9 | Check both atomicity and simultaneous bank demand, including two faulty designs with the correct sum. |
| [114 · Reconvergence](rules_114_reconvergence/README.md) | Core.IC, Core.TransferLaw, BF4, CS1 | §§3, 4, 11 | Rejoin a one-edge path and a five-stage pipeline under randomized stalls. Detect a duplicated tag. |
| [115 · PushNB models](rules_115_pushnb_models/README.md) | Appendix H §3, Core.NBDecisionSnapshot, E4 | §§3, 8, 11 | Compare the same API windows and wire transfers against four explicit models. |
| [116 · Logical retry](rules_116_logical_retry/README.md) | Q.CT.Retry, KP9, B.CT.Guard | §§9, 11 | Test one obligation across attempts, with separate checks for credit, identity, guard progress and post-success use. |
| [117 · Self-connected FIFO](rules_117_self_channel/README.md) | J.OrdinaryConstructiveProfile O2, E4 | §§2, 4 | Distinguish two endpoint histories when one process sends to itself. |
| [118 · Drain diagnostic](rules_118_drain_check/README.md) | Core.DrainedTestObservation | §§8, 11 | Require acceptance, empty inventory, permitted outstanding requests and no future stimulus. |
| [119 · Push and sync](rules_119_push_sync/README.md) | Core.SyncProtocol SP3, E5, Appendix H §3 | §3 | Test the fence against first admission while separately recording the API return and final delivery. |
| [120 · Reset with pending output](rules_120_reset_offers/README.md) | Appendix H §3, RW2–RW4, BF1–BF2 | §§5, 11 | Find both unread PushNB successes and account for their disposition at reset. |

In 005 and 010, a designated negative control must be rejected for the
test to pass. In 009, the Policy S plain-FIFO case must exhibit the stated
blocked condition throughout the observation window. The console reports
these expected outcomes separately from simulation failures. Example 012
also detects a faulty idle gate, 013 checks both failed Read decisions,
and 015 checks two faulty support graphs under Policy S.

Document baseline for every reference in this bundle

* `catapult_user_view_scheduling_rules_17dec26_posted.docx`
* `formal_architecture_guide_17dec26_posted.docx`

## Reading the traces

All runs use SystemC. The default build selects DIRECT_PORT with the
mini_matchlib input skid behavior described in Appendix H §3. The
`-D__SYNTHESIS__` build selects CATAPULT_VIEW for the serial blocking
calls. Policy S is an issue discipline. The choice of port implementation
also affects storage and timing in this kit. Neither flag runs HLS.

The testbenches distinguish actual transfers on the selected ready/valid
pins from C++ call returns. Atomic groups use explicit handshakes. A
testbench samples the old pins at the rising edge, then checks registered
effects after the update. For additional post-edge checks, 100 ps is a
testbench sampling offset within the 1 ns clock. It adds no DUT latency.

In 001 and 010, edge 0 is at 7 ns. In 002–009 and 011–120, edge 1 is at 7 ns.
The clock is shared by the independent trials within an example. Text from different trials
on the same edge may print in either order.

`rules_common/edge_fifo.h` implements the stated positive FIFO entry test
using mini_matchlib message ports. Both FIFO ends use explicit pins, so the
module has exactly the declared number of entries. The code deliberately
separates a FIFO's physical occupancy from any peer-side port storage.
`rules_common/sim.h` provides clock, reset, VCD and status helpers.

## Comparing the Appendix Q examples

Examples 016 and 017 measure two distinct storage arrangements. In 016 the
pair reserves one empty result slot at issue. In 017 the process can hold
a pair while the output port holds the preceding one in the default build.
Both examples use [staging.h](rules_common/staging.h) to model independent
movement before retirement.

Examples 018–020 evaluate the same expression on the same initial tuples
using separate paths, a whole-tuple cache or partial caches. The
[common terminal and ingresses](rules_common/triple.h) and
[shared testbench](rules_common/triple_test.h) separate the physical
computation from logical admission records. The internal pins in VCDs
are debugging evidence. These examples designate the logical Pop returns
at internal endpoints outside the observed physical DUT interface.
Every retiring group uses explicit ready, valid and data signals.

## Reading the Appendix L comparisons

Examples 021–025 use SystemC for every instance, including the timing
targets that play the part of the implementation in the narrative.
No generated RTL is needed. Search choices and fault controls are
fixed separately from the expected results. A reported mismatch or
rejection in these examples is required where the local README predicts
it. Acceptance depends on observing the expected distinction.

In 024, order matters because both tagged words share one FIFO.
In 025, the two independent outputs use separate FIFOs and have no
required order between them. The local README states the retained
observations in each comparison.

## Reading the order and fence checks

Examples 026, 027 and 030 first check physical requests, transfers and data.
The monitors apply the named rules to those events and enumerate the
down-closed subsets of the resulting graphs with
[small_order.h](rules_common/small_order.h). A subset allowed by the
order may never occur as a prefix of the simulated run.

Examples 028 and 029 share a [one-word RAM](rules_common/split_memory.h)
and a [fence checker](rules_common/memory_audit.h). Each trial declares
the required effects independently of the transaction log. The first
rejection must occur at the predicted edge, even if later traffic leaves
the RAM with the expected final word. Both examples include intentionally
invalid schedules that must be detected for the simulation to pass.

## Signals, configuration and reset

Examples 031–034 distinguish assignments, physical samples and recorded
events. A wire holding the same value does not tell you whether another
Write occurred. A complete configuration transaction can exist with no
later evaluations of a field. The tests use explicit observations of
the anchor or transaction together with the relevant value.

Example 035 compares the ending-epoch transfer inventory with the words
actually discarded. The neighboring channel runs during reset. A control
case shows how erasing RESET can invalidate a reset-free property even
when projection preserves every required path between retained groups.

## Pipeline control and progress

Examples 036 and 037 check when transfer, movement and local computation
can be visited in sequence while preserving the sampled edge. In 037 the
slotless case checks the direct synchronous action and must reject the
attempted factorization through a missing slot.

Examples 038–040 use explicit controller state and fixed final inputs.
The clocks keep running. The monitors check that a whole transition
returns to the same state once the drivers have terminated. For these
deterministic loops the same transition then repeats. A refusal is an
error only where the applicable service conditions continue to hold.
No fixed cycle limit is inferred from B.OF. The tests include expected
failures of individual controllers or mappings.

## Reading the completion examples

Example 041 checks both endpoints of an ordinary primitive. Examples
042–044 distinguish physical capacity, movement permitted by a witness
and the dependencies needed to justify a release. The compiler flags
select port behavior. The code implements the movement selection and
atomic handshake equations explicitly. A stalled witness attempt or
a cycle in one proposed certificate is inconclusive for other routes.

Example 045 uses an actual testbench handshake as its acceptance target.
It checks the outstanding Pop separately and includes the empty prefix
in the progress-domain comparison. Missing service and failure to
protect an obligation have different consequences.

## Observation steps and source progress

Examples 046–049 extend [007](rules_007_r2c_sample/README.md). The DUT and
channels produce the sampled values, decisions and handshakes. The
testbenches use [r2c_ledger.h](rules_common/r2c_ledger.h) to apply the
declared source steps to those observations. A cut within a cycle is a
point in that source interpretation. The SystemC delta cycles implement
signal propagation. They do not assign the formal cut order.

Examples 046 and 050 count a failed poll once for its caller. Example 050
reports the largest number of failures in one B4 stretch for each of
three views of the same execution. That number is a lower bound on the
number of counted steps.

## Reset facts and configuration ownership

Examples 051–053 and 055 distinguish the startup reset used by the testbench
from a scripted local reset inside the run. Their READMEs specify which
processes, endpoints and observations are affected. Example 054 isolates
the reader keys and grouping rule with no dynamic reset.

Examples 053 and 055 include invalid control runs with the same output
bytes as legal runs. The checker must identify the first forbidden pin
change or use. Example 054 also tests malformed copies of committed
groups. A successful simulation requires every expected rejection.

## Timing, ownership and physical handshakes

Examples 056–060 compare the same data under different choices of timing,
Issue attribution or endpoint behavior. In 056 the harness enumerates
the two internal alternatives of a SystemC implementation model. In 057
the controller explicitly defines which requests appear in a single
update. Examples 058–060 check ownership, returns and actual endpoint
effects separately from the transferred data.

The expected timing mismatch in 056, rejected schedules in 057 and 058,
and lost samples in 060 are part of the tests. Each local README explains
which observations distinguish the cases.

## Gating and synchronization

Examples 061–065 use explicit request and grant equations to expose the
boundary under test. Examples 063–065 use mini_matchlib sync calls for
the peer. The scheduled controllers implement the declared timing in
both builds, including any permitted early reach or joint completion.
Port selection alone does not create those schedules.

Compare the request with its actual complement in 061, the two sides
of the same fence in 062, and preparation with physical commitment in
063. In 064 and 065, check access to current capacity independently of
both ordinary backpressure and withdrawal of future-only capacity.
The tests require rejection of the specific invalid controls at their
predicted samples. See the individual READMEs for each case.

## Pending work, Issue timing and capture

Examples 066–068 distinguish request status, permission to complete work
and the right to use a saved result. In 067 and 068 a faulty run returns
the same bytes as a legal run. The writer and reset checks explain the
different verdicts. Example 069 checks each proposed Issue against the
actual transfers. Compare 070 with 003 to see how adding a reserved slot
changes the physical read without advancing the atomic retirement.

The controllers in 066–070 explicitly set the relevant request timing in
both builds. Examples 066 and 067 use overlapping schedules. Their pin
logic remains explicit with Policy S ports. The local READMEs identify
each intentional violation. The checks require the predicted diagnosis
as well as the expected transfers.

## Fairness, transfer legality and circular backpressure

Examples 071–075 use Appendix N's service and diagnostic examples.
In 071 a withheld grant prevents overlap. In 072 the environment may
leave a waiting producer without a scheduled consumer. In 073 a queue
can actually violate its transfer law. In 074 a restored payload at
commit cannot erase a prior fault. Each checker distinguishes the
expected obstruction or violation from an unexpected test failure.

Example 075 uses ordinary library calls throughout. The two builds
differ in when a subsequent Pop is reached. In the small Policy S
case the ring must remain stalled even as a separate required byte is
delivered. Adding a single slot breaks the wait. See 072 and 075 for
the distinct observations at the library and physical boundaries.

## Which histories and observations support a safety claim?

Examples 076 and 077 distinguish the source run used to check a property
from the implementation cuts under comparison. In 076 a shorter source
run suffices for a restricted claim. In 077 a failed search at 120 stays
on record even after the successful comparison at 100 covers the original
domain. Example 078 checks whether a matched history stays unchanged.

Examples 079 and 080 compare a property computed from transaction records
with a check that needs physical time. The logger in 079 must merge a
whole edge before deciding. The driver in 080 actually responds to time,
so matching its seed and its first grant can still yield different inputs.
These are finite SystemC experiments with the declared observation choices.

## Signal decisions, event order and channel storage

Examples 081–083 instantiate the documents' Read, class-rank and alternating
slot examples. In 081, count actual evaluation sites over both continuations.
In 082, distinguish physical time from the order required within a cycle.
In 083, compare a stream of equal-valued results by their slot owners and
compare the two explicit issue schedules under the same sink conditions.

Examples 084 and 085 are supplemental tests motivated by the cited passages.
The four-edge permission sweep in 084 uses explicit atomic pins in both
builds. The reset experiment in 085 uses ordinary calls to expose the
library's own prefetch behavior. Its monitor distinguishes transfer into
the reader from return to the caller, even across a mid-run reset.

## Signal placement, hidden transfers and preparation

Examples 086 and 087 exercise the introductory SystemC code in the rules.
The monitors identify the first divergence and check repaired source code.
For 087, decide whether the intended interface uses one value for the loop
or interacts on each iteration. That choice determines the valid results.

Examples 088 and 089 instantiate two guide examples. In 088 the producer
uses an explicit eager or serial schedule. The checker hides an event
only after recording its operational effect. In 089 the two preparation
orders are controlled inputs to the experiment, so scheduler ordering
cannot silently decide the winner.

Example 090 is a supplemental test of the unidirectional messaging advice.
The same request and response FIFOs appear in every trial. Only one of
the three reuse policies waits for the response before releasing the resource.

## Frame updates, workload witnesses and latency experiments

In 091, compare the same input pair across two configurations. The empty
image still has a sync transaction. Example 092 compares a serial witness
and an eager match against the actual library calls. Example 093 checks
whether a proposed pair of service requirements can hold together before
drawing any conclusion about delivery.

Examples 094 and 095 are supplemental experiments. In 094, distinguish
changing the source order from reversing a request in the implementation.
In 095, the kit's connections_rand_stall.h supplies a pacer in each
testbench driver. The regular suite runs one seed. The example README
includes the optional 64-seed sweep and explains the replay checks.

## Signal timing, termination and nonblocking boundaries

Example 096 checks the signal timing from the RTL analogy. Compare it
with 086, which inserts a blocking call before a Read. Examples 097 and 098
show why the point where a verification tool stops cannot be used as a
modeled end of test. The STOP lines in 098 are expected watchdog records.
The simulation still checks the intact record and the bounded search.

Examples 099 and 100 are supplemental experiments. In 099, compare the
device pulses even when every message transfer matches. In 100, examine
trial 0x30 on edges 385–390. One input word can be waiting in the skid
while the next successful API call has a pending output offer. The
README explains why this distinction matters when applying Appendix H.

## Mixed groups, memory, decisions and independent anchors

Compare 101 with 070. A direct rendezvous changes which positive Pop
capture schedules the standard profile permits. Both examples use
explicit group pins in both builds. Examples 102 and 103 exercise separate
questions about a memory mapping. In 102 check the logical value crossing
the process boundary. In 103 keep every selected transfer from the
unrelated producer while the client is blocked.

In 104 compare the decision records even when the A and B transfers are
identical. In 105 compare the samples even when the retained signal after
both descriptors is identical. The individual READMEs give the expected
negative controls and the limits of each comparison.

## Call timing, update requests and boundary checks

Example 106 dates Push calls and Pop returns in the minutes used by
Appendix A. Minute 1 starts at edge 0. Example 107 extends 091 with an
environment request and old work that can continue after a protected
update. In 108 and 109, compare the idle ready signals as well as the
transfer logs. In 110, check the reach marker itself before using it to
locate the first sample for future-only capacity withdrawal.

## Supplemental experiments on control, capacity and identity

In 111, check the untaken sites as well as the completed transfers.
In 112 the physical sender waits for each handshake so the effect of a
reader skid can be measured separately. In 113 the monitor checks bank
allocation even when the entire group transfers on one edge. Example
114 includes a reproducible multi-seed experiment using the kit pacer.
Example 115 reuses the caller header in 100. It distinguishes the wire
between two storage locations from the interface observed by the caller.
Keep both directories in place when building individual examples.

## Retry, endpoint ownership and outstanding work

In 116 the logical obligation survives a miss. In 117 one process owns
both endpoint directions. The drain check in 118 covers both active work
and future inputs. Examples 119 and 120 build on the timing measurements
in 115. Example 119 checks a candidate commitment boundary. Example 120
counts pending and prefetched data independently at reset. Neither test
infers an implementation storage layout from library calls alone.

The checks cover the stated finite executions and additional controls
identified in the READMEs. They do not establish the general theorems or
verify a synthesized implementation.
