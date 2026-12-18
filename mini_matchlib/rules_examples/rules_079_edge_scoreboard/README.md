# 079 · Merge a complete edge before checking the ledger

## Document references · 17 December 2026

* Scheduling rules Appendix J, “Constructive source-property discharge and monitor contract”, especially “Monitor example and extensionality”.
* Formal architecture guide §6, “What the monitor can observe”. See §2 on required order versus physical time.

## Run both builds

After sourcing the kit environment, run `./build.sh && ./sim_sc` here.
Repeat with `./build.sh -D__SYNTHESIS__ && ./sim_sc`. Pass a filename
stem to `./sim_sc` to save a VCD. See the [suite notes](../SCHEDULING_EXAMPLES.md).

## A property of the observed records

Two independent generators supply a request and a response. Each byte
carries a four-bit transaction key above a four-bit value. Require each
retained response to have one retained request with the same key and
value one lower. There is one occurrence per role and key. The monitor
has no basis for adding a causal edge between the generators.

Each edge supplies a complete bucket. Two ledgers merge the records in
opposite logging orders. Only then does the checker evaluate the
property. The extra `naive` signal reports an intentionally premature
check within each nonempty response-first bucket.

| Trial | Request | Response | First failed checkpoint | Final verdict |
|---|---|---|---|---|
| together | 3 | 3 | none | valid |
| spaced | 2 | 5 | none | valid |
| reverse | 4 | 2 | 2 | valid |
| wrong_byte | 3 | 3 | 3 | invalid |
| wrong_key | 3 | 3 | 3 | invalid |

The good pair is 0x17 and 0x18. Wrong byte sends 0x19 and wrong key
sends 0x28. Together would fail spuriously if the logger checked the
response before merging the request. Reverse really has a completed
checkpoint with a response alone. Its later valid history cannot erase
that prefix failure.

The first three final ledgers agree. Only spaced satisfies “the request
was on a strictly earlier cycle”. That timing test uses evidence outside
the selected ledger. Both builds use blocking Pushes and continuously
ready sinks.
