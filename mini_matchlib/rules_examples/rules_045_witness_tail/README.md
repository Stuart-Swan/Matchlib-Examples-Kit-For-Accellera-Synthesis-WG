# 045 · Acceptance of R and completion of W

## Document references · 17 December 2026

* Scheduling rules Appendix K, K.CT.Instance, K.CT.SerialWitness, K.CT.ProgressScope, K.CT.FullWitnessCompletion FW1–FW4 and the “Domain check” following the full-witness variants of the six constructions.
* Formal architecture guide §8, “How long must service continue?” and “When the claim includes every unit in W,” including the trailing Pop and reset checks.

## Run both builds

After sourcing the kit environment, run `./build.sh && ./sim_sc` here.
Repeat with `./build.sh -D__SYNTHESIS__ && ./sim_sc`. Pass a filename
stem to `./sim_sc` to save a VCD. See the [suite notes](../SCHEDULING_EXAMPLES.md).

## Fix the acceptance and the four units first

All trials have the same depth-two FIFO and no credit cap. Choose a
conservative floor g = 1. P0 admits 10. D0 retires 10. P1 admits 11.
A is the testbench's actual rendezvous accepting token 99. The target
R contains A alone. The completed witness W contains P0, D0, P1 and A.
There is no obligation to retire 11 in W.

In the serial witness, one preparation cycle delays the second Push.
P0, D0, P1 and A complete on edges 1, 2, 3 and 4. D0 supplies the
floor predecessor of P1. The comparison controllers can admit P1 on
edge 2 with the actual extra space. They offer 99 on 3. The testbench
accepts it on 4. Only that handshake establishes R.

## The same accepted report, different outcomes

| Trial | D0 | First complete W | Sampled cuts in FW3 domain | Reset loses an obligation |
|---|---:|---:|---:|---|
| witness | 2 | 4 | 0 | No |
| late | 6 | 6 | 0 | No |
| missing | Absent | Absent | 11 | No |
| discard | Absent | Absent | 11 | Yes |
| off | Absent | Absent | 0 | No |
| discard_off | Absent | Absent | 0 | Yes |

The comparison consumer reaches its site on 6. Missing deliberately
withholds the request. The two discard trials reset the island on 6
and hold it there, with no epoch preservation. The monitor retains the
old history. It never fabricates D0 from a discarded byte.

Clocks continue. The separately supplied service input enable must
remain high for the requested duration. In off and discard_off it falls
on 5, after R. No independent assumption promises the controller will
assert the request. In particular, missing is an exposure failure to
investigate. All six schedules are included in this audit.

## Why the whole execution matters

After the driver finishes, the controller, FIFO and inputs reach a
fixed point, checked across edges 9 and 10. The producer has finished
or remains in reset. The receiver has no countdown. Repeating the
transition cannot supply a missing D0. This gives the continuation used
for the domain check without treating a timeout as noncompletion.

Every trial accepts R, so none contributes a pair to ProgressScope_R.
Where W stays incomplete with extended service, all sampled prefixes
are in ProgressScope_W, including the empty prefix and edges 1–3.
The 11 cuts counted here are the empty prefix and ten whole edges.
They are a finite sample of that domain. Failure to protect D0 defeats
FW2 independently of the service filter, including in discard_off.

The test uses SystemC schedules and explicit testbench acceptance in
both builds. It checks the local domain and protection distinctions,
without asserting that the faulty controllers satisfy the theorem.
