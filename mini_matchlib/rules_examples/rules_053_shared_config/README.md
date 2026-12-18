# 053 · One reset-stable pin, two reader epochs

## Document references · 17 December 2026

* Scheduling rules Core.RegisteredResetBatch RBP3(a), Core.AnchorConfigObservation CO1, J.ResetConfigurationEpoch and Appendix S.6, “For reset.”
* Formal architecture guide §5, “What survives an affecting reset,” especially the paragraphs on fresh real initial anchors and overlapping obligations. See also §7, “Registered reset and R2C facts.”

## Run both builds

After sourcing the kit environment, run `./build.sh && ./sim_sc` here.
Repeat with `./build.sh -D__SYNTHESIS__ && ./sim_sc`. Pass a filename
stem to `./sim_sc` to save a VCD. See the [suite notes](../SCHEDULING_EXAMPLES.md).

## Which reader still requires the old value?

P and Q independently anchor cfg = 7 on edge 1 and use it on 2. Each
stability obligation runs from that reader's initial anchor through the
end of its epoch. The monitor checks the pin on every live edge, even
when the reader never looks at it. Each CO1 record carries the reader,
epoch, anchor and actual value.

P resets on 3, reaches START on 4 and completes a new initial wait on
5. Only together resets Q as well. Enabled readers sample on 6. The
external reporter packs P into the high nibble and Q into the low
nibble for a transfer on 8.

| Trial | Pin on 4 | Pin on 5 | Reader keys | Output | Expected verdict |
|---|---:|---:|---:|---:|---|
| partial | 7 | 7 | 3 | 0x77 | Accept |
| together | 9 | 9 | 4 | 0x99 | Accept |
| glitch | 9 | 7 | 3 | 0x77 | Reject at 4 |
| unused | 7 | 7 | 3 | 0x07 | Accept |

In together both obligations have ended when the pin changes. In glitch
Q's obligation continues through the change and restoration. The same
data reaches both outputs as in partial. The test must still detect the
violation. In unused P has a complete second anchor record even though
its new epoch contains no evaluation. Its cleared result remains zero.
