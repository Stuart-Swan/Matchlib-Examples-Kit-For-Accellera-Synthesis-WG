# 055 · Retained configuration and restarted parity

## Document references · 17 December 2026

* Scheduling rules Appendix S.3, “Registered fact checks,” and S.6 on CO2 disposition. See RBP3(b), Core.SyncProtocol SP4–SP5, G.R2CResetLedger and J.ResetR2CFactCorr.
* Formal architecture guide §5, “What survives an affecting reset” and “R2C signals from one settled snapshot,” and §7, “Registered reset and R2C facts,” especially the combined JX4 case.

## Run both builds

After sourcing the kit environment, run `./build.sh && ./sim_sc` here.
Repeat with `./build.sh -D__SYNTHESIS__ && ./sim_sc`. Pass a filename
stem to `./sim_sc` to save a VCD. See the [suite notes](../SCHEDULING_EXAMPLES.md).

## What survives in each ledger?

The first ready offer on edge 1 authorizes the environment to present 7
with valid. The pair commits on 2. The reader uses 7 on 3, then offers
ready for transaction 2. Its peer has supplied no valid when reset-only
edge 5 clears that pending identity. Both endpoints follow the same
reset disposition. Transaction 2 never commits.

In retain the reader keeps the governing record for transaction 1.
The environment preserves its pin and there is no unfinished old use.
In renew RESET invalidates the binding. A new ready offer on 7 permits
the peer to present 9 and complete transaction 3 on 8. The next physical
use is on 9. The result transfers on 11.

| Trial | Required policy | Committed Config records | Result | Expected verdict |
|---|---|---|---:|---|
| retain | Retain | (1,7) | 7 | Accept |
| renew | Fresh | (1,7), (3,9) | 9 | Accept |
| stale | Fresh | (1,7) | 7 | Reject unbound use on 9 |
| drift | Retain | (1,7) | 9 | Reject pin change on 8 |

Each invalid control reproduces the final output of a valid trial.
The qualification check uses the disposition fixed before simulation.
It cannot switch the contract to justify the data.

## One R2C restart in every run

The parity component observes the low bit of the result register.
The register initializes to 1 and all sampled values are odd. The
ordinary observation emits 1 at ordinal 1 on the first cycle close.
It is inactive on the reset-only edge. RESET clears the comparison
state and keeps the ordinal. The repeated 1 emits at ordinal 2 with
fresh START on 6. This restart creates no configuration transaction.
The monitor checks both histories on the same samples.
