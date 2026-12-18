# 097 · Stopping a recording, ending a test or losing a reader

## Document references · 17 December 2026

* Scheduling rules Appendix R.6, “Testbench after R” and “Opportunities after R”, K.CT.FullWitnessCompletion FW2–FW3, K.CT.QualifiedExecution and Core.DeclaredTerminal.
* Formal architecture guide §11, “What can go wrong after acceptance?” and §8 on the duration of service.

## Run both builds

After sourcing the kit environment, run `./build.sh && ./sim_sc` here.
Repeat with `./build.sh -D__SYNTHESIS__ && ./sim_sc`. Pass a filename
stem to `./sim_sc` to save a VCD. See the [suite notes](../SCHEDULING_EXAMPLES.md).

## One acceptance, seven continuations

The same depth-two FIFO admits 10 on edge 1 and 11 on edge 2. The
testbench accepts token 99 on edge 3, satisfying R. The chosen W also
includes both admissions and the Pop of 10. The first word is still in
the FIFO. A controller should expose the Pop opportunity on 5, and a
live reader owes ready on 6 if triggered. The second word can stay.

History and record are masks. Bits 1 and 2 denote admissions, 4 denotes
acceptance and 8 denotes the trailing Pop. The monitor is outside all
of the modeled trials. It retains the complete history even when a
trial stops logging.

| Trial | History / record | First observed fault | Classification code |
|---|---|---|---|
| normal | 15 / 15 | None | 0 |
| log_only | 15 / 7 | None | 0 |
| end | 7 / 7 | 4 | 1, premature modeled end |
| exit | 7 / 7 | 4 | 1, needed reader exited |
| assumed | 7 / 7 | 6 | 2, separately assumed service missed |
| required | 7 / 7 | 6 | 3, required response missing |
| no_trigger | 7 / 7 | 5 | 4, controller failed to expose the site |

End and exit take effect after edge 3. End freezes the trial, with
subsequent samples showing the held state. Exit terminates only the
reader, so the controller can still produce a trigger. In both cases
FW2 protection fails although the FIFO still contains both words.
The monitor samples the disposition at the next edge.

The assumed and required trials have identical physical behavior and
different stated contracts. In no_trigger the response obligation never
starts. The missing trigger violates the controller obligation instead.
Both builds hold the report until physical acceptance and drive reader
ready explicitly. No timeout or reset is needed for these diagnoses.
