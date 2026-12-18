# 032 · One configuration update and three Read anchors

## Document references · 17 December 2026

* Scheduling rules Appendix S.5, “Direct-input checks.” See J.AnchorDirectInputLift, CO2–CO4 and the sync-controlled update protocol under “Direct Inputs.”
* Formal architecture guide §5, “Direct inputs and retained values,” especially “One update, two later Reads” and the table immediately below it.

## Run both builds

After sourcing the kit environment, run `./build.sh && ./sim_sc` here.
Repeat with `./build.sh -D__SYNTHESIS__ && ./sim_sc`. Pass a filename
stem to `./sim_sc` to save a VCD. See the [suite notes](../SCHEDULING_EXAMPLES.md).

## The first two trials retain Reads

The initial wait a completes on edge 1. The reader offers ready from
edge 2. After seeing ready, the writer or external environment establishes
7 with the valid offer. Both endpoints complete the paired g on edge 4.
The reader takes the later unary wait h on edge 5.

| Key | Edge | Retained Read | Modeled process Write at this anchor |
|---|---:|---:|---|
| a | 1 | 3 | None |
| g | 4 | 7 | 7 in modeled only |
| h | 5 | 7 | None |

The modeled and external trials have identical cfg samples. Only the
modeled writer executes a process Write in the observed design. The
external driver supplies the same update outside that process inventory.
The monitor checks the complete keyed sequence and rejects a copy with
the last Read moved to g even though every numeric value is unchanged.

## Two separate CO2/CO4 trials

Here the reader has no initial use. In used, it evaluates cfg after g
and h. In unused, it never evaluates cfg. Both trials record exactly one
Config at the committed g with value 7 and zero observable process Reads
of cfg. Neither a later wait nor a later use adds a transaction.

The monitor checks physical evaluations separately from record selection.
A configuration record is a member of the paired unit. The observation
choice is fixed for each trial. Both builds use mini_matchlib sync calls.
