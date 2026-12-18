# 116 · One logical obligation across failed attempts

## Document references · 17 December 2026

* Scheduling rules, Appendix Q, Q.CT.Retry, Appendix K KP9, B.CT.Guard and Core.NBDecision.
* Formal architecture guide §9, KP9, and §11 on the logical retry evidence. Compare [022](../rules_022_retry_count/README.md) for visible failure counts.

## Run both builds

After sourcing the kit environment, run `./build.sh && ./sim_sc` here.
Repeat with `./build.sh -D__SYNTHESIS__ && ./sim_sc`. Pass a filename
stem to `./sim_sc` to save a VCD. See the [suite notes](../SCHEDULING_EXAMPLES.md).

## What survives each miss?

One descriptor with key 7 must send 42. The receiver's guard needs three
service steps. It opens on edge 4 even if no attempt happens to be made
then. A credit is charged on the one successful transfer. Policy S uses
PushNB directly. The default sender drives one-edge attempts explicitly
to keep the guarded boundary at zero storage. Each report uses an ordinary
Push. The countdown, key, credit and failure counter are diagnostic.

| Trial | Misses through edge 10 | Success | Report | First failed check |
|---|---:|---:|---:|---|
| dense | 3 | 4 | 42 | none |
| sparse | 2 | 5 | 42 | none |
| changed | 3 | 4 | 42 | key changed on 1 |
| lost | 1 | – | – | credit consumed on 1 |
| reset_rank | 10 | – | – | progress replenished on 1 |
| visible | 3 | 4 | 45 | report includes misses on 5 |

The first two runs agree when only the logical delivery and report are
selected. Their raw attempts and timing differ. Changing the key preserves
the two selected bytes but breaks the identity requirement. The last case
needs a separate account of failure-dependent behavior. The bounded runs
exercise these obligations under the stated service schedules only.
