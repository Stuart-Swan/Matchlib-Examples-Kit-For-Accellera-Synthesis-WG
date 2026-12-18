# 117 · A process connected to both ends of one FIFO

## Document references · 17 December 2026

* Scheduling rules, J.OrdinaryConstructiveProfile O2, Core.IC, Core.PolicyS and E4. See Appendix H §3 for the native receiver.
* Formal architecture guide §2, “Ordinary FIFO order”, and §4, “A FIFO with two selected transfers”. Compare [112](../rules_112_capacity_sweep/README.md) for two separate owners.

## Run both builds

After sourcing the kit environment, run `./build.sh && ./sim_sc` here.
Repeat with `./build.sh -D__SYNTHESIS__ && ./sim_sc`. Pass a filename
stem to `./sim_sc` to save a VCD. See the [suite notes](../SCHEDULING_EXAMPLES.md).

## Two directions, one owner

One process sends 17 and 34 to itself and reads both in order. In the
explicit serial controller no receive request starts before the second
send completes. The overlap controller offers the first Pop alongside
the second Push. The calls trial executes the ordinary C++ sequence.
All three schedules use exactly the same FIFO implementation.

| Depth | Schedule | Second admission | FIFO read edges |
|---|---|---:|---|
| 1 | Serial pins | – | – |
| 1 | Overlap pins | 3 | 2, 4 |
| 1 | Native default | 3 | 2, 4 |
| 1 | Native Policy S | – | – |
| 2 | Serial pins or native Policy S | 2 | 3, 4 |
| 2 | Overlap pins or native default | 2 | 2, 3 |

With one cell the strict serial sender cannot free the cell until it
has finished its blocked send. There is no independent reader. In the
overlap trial the old full state allows only the Pop on 2. With two
cells the old state on edge 2 permits both actions. The native default
can prefetch, and its Push return may precede the physical admission.
Only the native trial relies on the library to select that behavior.

The lost control drops the Pop result when both endpoints transfer on
edge 2. The physical queue still drains correctly. The per-direction
return check catches the missing 17 before 34 reaches the caller. This
is a supplemental test of endpoint identity under a shared owner.
