# 089 · When two local preparation steps compete

## Document references · 17 December 2026

* Formal architecture guide §4, “Locality theorems and their limits”, the P and Q example with separate FIFOs and one eager preparation.
* Scheduling rules Appendix J, J.OrdinaryLocalEvidence “Preparation independence for LP0 and LP4”, J.OrdinaryGlue “Preparation check for LP0 and LP4”, J.OrdinaryUpdatePrepare and the scope of C0/C4 in J.LocalOriginContracts.

## Run both builds

After sourcing the kit environment, run `./build.sh && ./sim_sc` here.
Repeat with `./build.sh -D__SYNTHESIS__ && ./sim_sc`. Pass a filename
stem to `./sim_sc` to save a VCD. See the [suite notes](../SCHEDULING_EXAMPLES.md).

## Does a peer change permission before Issue?

Two producers use separate one-entry FIFOs. At most one may prepare a
later call early in the first window. A fixed selection grants P or Q
at entry. In the first-arrival variant, whichever attempted step moves
its cursor first claims the permission even though no request has issued.
A denied or deferred step follows the ordinary path in the next window.

The window model executes the two local steps in the chosen order on edge 1.
The VCD records the intermediate and final cursor masks. An explicit launch
stage separates this experiment from the later blocking library Pushes.
Early calls transfer on edge 3 and ordinary calls on 4. Each FIFO delivers
its byte one edge later. P always sends 41 and Q always sends 42.

Each build covers three laws, both orders and all four attempted sets,
including neither, for 24 trials. P is bit 1 and Q is bit 2.

| Law | Union of successful steps with one applicant at a time | Both apply, P first | Both apply, Q first |
|---|---:|---:|---:|
| Fixed P | 1 | 1 | 1 |
| Fixed Q | 2 | 2 | 2 |
| First arrival | 3 | 1 | 2 |

The last row supplies a counterexample to composing the two local
permissions. Both applicants succeed alone and neither order admits
both together. The first order can still realize a target requiring P
alone to prepare early when Q can defer. The test checks these finite
cases only. A direct C0/C4 argument would also need its other premises.
The two builds share the explicit window model and use ordinary ports
for the subsequent traffic.
