# 102 · What crossed the memory boundary?

## Document references · 17 December 2026

* Scheduling rules, shared-memory value flow in the memory-interface discussion, Core.MemLowering, Core.MemFaithful and Core.MemProfile MP1–MP4. Core.MemSyncOrder is a separate check.
* Formal architecture guide §5, shared-memory lowering and the qualified memory mapping profile.

## Run both builds

After sourcing the kit environment, run `./build.sh && ./sim_sc` here.
Repeat with `./build.sh -D__SYNTHESIS__ && ./sim_sc`. Pass a filename
stem to `./sim_sc` to save a VCD. See the [suite notes](../SCHEDULING_EXAMPLES.md).

## Same access order, different values

A writer stores X, waits for installation and releases the reader at a
paired sync. The reader loads X and pushes its low bit. A one-address
memory thread owns the backing word and an initially warm copy of 5.
The selected logical boundary includes the stored data, the sync, the
load address, its returned data and the downstream result. The cache and
RAM state in the waveform are diagnostic. The oracle derives X from the
committed store without consulting either physical copy.

In both builds expect store on edge 1, sync on 3, load request on 4,
return on 5 and output on 6.

| Trial | Store | Read source | Read | Output | Mismatches |
|---|---:|---|---:|---:|---|
| base | 9 | RAM | 9 | 1 | none |
| refetch | 9 | RAM after invalidation | 9 | 1 | none |
| hit | 9 | updated line | 9 | 1 | none |
| hidden | 9 | stale line | 5 | 1 | read |
| visible | 8 | stale line | 5 | 1 | read and output |

The stale controls preserve access order, including the fence. Only the
value-labeled return reliably distinguishes these faults. This is a
single ordered store/load experiment. A reusable mapping still needs
the full profile evidence. See [028](../rules_028_memory_fence/README.md)
for split effects and fence coverage.
