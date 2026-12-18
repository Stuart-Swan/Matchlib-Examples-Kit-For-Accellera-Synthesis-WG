# 107 · An environment request for a configuration update

## Document references · 17 December 2026

* Scheduling rules, “Direct Inputs”, the final paragraph after the image example on an environment-initiated update, and Core.SyncProtocol on protection of old uses.
* Formal architecture guide §3, “Updating a direct input”, and §5, “Direct inputs and retained values”. Compare [091](../rules_091_image_sync/README.md) for a DUT-initiated update.

## Run both builds

After sourcing the kit environment, run `./build.sh && ./sim_sc` here.
Repeat with `./build.sh -D__SYNTHESIS__ && ./sim_sc`. Pass a filename
stem to `./sim_sc` to save a VCD. See the [suite notes](../SCHEDULING_EXAMPLES.md).

## Distinguish the request, permission and actual update

An old job needs four times its multiplier on edge 5. Its governing
value is 3. The environment sends a request on edge 1 and wants to
change the pin to 7. The controller can wait for the job to finish or
let the worker retain an isolated operand. The environment observes
held sync ready, drives the new value with valid and keeps it stable.
The next job's configuration register must capture 7 on the sync edge.

| Trial | Ready from | New pin from | Sync | Old result at 6 | First error |
|---|---:|---:|---:|---:|---|
| drain | 7 | 8 | 8 | 12 | none |
| saved | 2 | 3 | 3 | 12 | none |
| too_soon | 7 | 2 | 8 | 28 | environment changes pin on 2 |
| unsafe | 2 | 3 | 3 | 28 | DUT offers ready on 2 |
| lucky | 2 | 7 | 7 | 12 | DUT offers ready on 2 |

The last trial delays the environment by four extra clocks. That happens
to preserve the answer. The unprotected first offer still fails because
the environment was entitled to change the pin sooner. The checker tests
the offer, pin change and operand separately. Both builds use the kit's
blocking request, paired synchronization and result calls. This example
models old-use protection with a separate worker and a registered copy.
It makes no claim about the placement of registers by an HLS tool.
