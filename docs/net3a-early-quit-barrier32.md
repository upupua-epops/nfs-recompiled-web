# NET-3A — Original early Quit32: HOST VM retention

## Conclusion and acceptance boundary

The supplied complete Safari logs demonstrate a new **HOST retention of the VM
while waiting for original ACK32**, before HOST can reach the existing Finish7
teardown. CLIENT has processed request32, sent the original reply and returned
from32; it then legitimately waits for HOST's request7. Its existing Finish7
admission is active. No new CLIENT7 permission is needed.

The prior policy reproduces this dependency20/20 times in isolated paired
Node/WASM. Only after that reproduction, the candidate adds one scoped rule:
**HOST, original callsite `0x4c590c`, `sub_4a6a10(20,32)`, native action4**.
The candidate completes40/40 pairs, including original32/7 requests, callbacks,
replies, ACK consumption and teardown returns. These automated results alone
do not prove the UI lifecycle; the subsequent **successful user-operated Safari
acceptance** is recorded below, including exits initiated from both roles.

Base: `81e1041d9194000777b7aa20cea8595f0f0e0c35`, `port-web`, plus the
preserved NET-3 automatic-role work. Implementation occurred without
commit/push/cleanup; the user subsequently authorized the joint NET-3/NET-3A
checkpoint. The initial failure chronology below remains historical evidence.

## Complete inputs and roles

| Log from `nfs3-net3-automatic-role-preview-20261111T155506Z` | Role | Bytes / SHA-256 |
| --- | --- | --- |
| `browser-log-2.txt` | Native HOST1; automatic requested/confirmed1, override0 |1,421,829; `997ed8b156d5cf233dd6194734aeca0fb7078e7645f2839f0209848ee00eb74c` |
| `browser-log.txt` | Native CLIENT0; automatic requested/confirmed2, override0 |1,332,755; `ef67b4e9255ea3d5b76abc0b6f057e7c6597a69ffa50a59157edac4576346354` |

Both files were read completely (900/931 lines). H/C references below are their
actual line numbers, not filenames interpreted as roles. The user explicitly
confirms Yes was pressed. Logs retain keyboard delivery but not the dialog's
selected-button text; no additional screenshot or unlogged UI action is invented.

## Execution chronology

Times below are embedded native timestamps, UTC. Snapshot publication times
are not execution timestamps and cross-browser timestamp differences are not
network-latency measurements.

| Time / evidence | HOST | CLIENT |
| --- | --- | --- |
|16:09:37.485 H496 /16:09:51.916 C526 | Automatic HOST role confirmed, serial1, no error | Automatic CLIENT role confirmed, serial1, no error |
|16:09:51.918 H559/C541 | Accepted stream65536 | Connected stream4 |
|16:10:13.515–.530, histories H892/C923 | Runtime8 `(30,8)` enters, original callback/ACK, returns | Original request8/callback/reply and return |
|16:10:17.584,19.533,20.412–.420 H891 | Enter events reach browser/SDL/WndProc; final keydown20.41256/20.41356/20.41428; key-ring consumption20.41974 | No claim that these keys were pressed on CLIENT |
|16:10:20.437640 H847/H892 | Enters32 `(20,32)` with native ESI4, clock7902 | — |
|16:10:20.437700 | `4a60e0` sends native payload `04dc2000` | — |
|16:10:20.444800 C878/C923 | — | Original `4a6c40` callback receives `04dc2000`; `4a6ccd` publishes request32 |
|16:10:20.445440–.445600 | Still waiting32 | Enters32 with ESI0, sends native reply `04002000`, returns from32; request clears |
|16:10:20.566620 | Has not entered7 | Enters existing Finish7 `(120,7)`, clock6750 |
|Final H892/C923 | PC `4a6ab0`, expected32; VM owner7486232, depth1,3 contenders,29,226.320ms hold; clock7902/deadline10462 | PC `4a6b87`, expected7; clock advances to10507; final short VM hold, no contenders |

The ring event's fields are read/write indices and capacity, **not a menu action
or barrier number**. The native control-action4 relationship is instead verified
against the original instructions and ESI4 at the unique32 call.

HOST receiver135640584 (`4df730`) is observed after transport wake, before VM
readmission:1795 wakes versus1794 readmissions. HOST RX2218/consumed2212/queued6.
CLIENT receiver remains active (2313 wakes/readmissions), RX12481/consumed12481,
queued0. HOST's final13 scoped calls/13 exits exclude the then-uninstrumented32;
CLIENT14 calls/13 exits includes its pending Finish7. Both have zero diagnostic
drops. CLIENT Finish7 has1 call/0 returns and26,566 handoffs: it is not deprived
of VM access in this interval. No role release, stream error/reset or timeout
explains the failure.

### What the HOST's six pending bytes represent

This is cross-layer evidence, **not an identification from length alone** and
not a direct raw dump of the unread HOST queue:

* Immediately before32, HOST RX/consumed2212 has FNV1a305162577; its TX12475 has
  hash2453914465. CLIENT has the matching opposite totals/hashes.
* `4f7030` frames a four-byte native payload using two-byte big-endian length4.
  HOST's recorded request therefore has bytes `00 04 04 dc 20 00`.
* CLIENT's original reply is `00 04 04 00 20 00`. Appending it to the prior HOST
  RX hash gives875916401, exactly matching final HOST RX and CLIENT TX2218.
* Appending HOST's recorded request gives1326527541, exactly matching final
  HOST TX and CLIENT RX12481. Each direction adds exactly six bytes and then
  stops. Original padding byte`dc` is preserved, not normalized.
* CLIENT's original callback/request/reply/return32 events independently agree
  with these deltas. No HOST request7 is emitted in the retained sequence.

The paired reproduction independently checks every actual frame byte, callback,
ACK and return. Hash arithmetic alone would not prove a packet's identity.

## Original native audit and distinction from earlier exits

Pinned Modern executable SHA-256:
`240a083a78ac3b836f0bdf3fe643a1c6568c12eefa5a186a2f6edd808596dca6`.
Read-only comparison checks1,901 distinct instruction records against its PE
bytes across12 relevant functions. Generated C++ is an inspected input, never
edited manually. Locations below refer to the pinned local generation:

| Function / location | Verified meaning |
| --- | --- |
|`44bac0`, `nfs3hp.14.cpp:12993`; `44bd1b..44bd2a` | Original frontend action branch maps code11 to return4. Continue returns1 and Restart2; these are not barrier identifiers. Physical selected row is not directly logged. |
|`4c4be0`, `nfs3hp.30.cpp:26603`; `4c4c07..4c4c0c` | Calls frontend then original multiplayer action coordinator `4c5720`. Its action4 branch `4c4c9f..4c4ced` updates world-loop exit flags and follows native audio/helper paths. |
|`4c5720`, `nfs3hp.30.cpp:29628` | Saves input action in ESI; checks multiplayer `6fd3b0` not0/1 and signed input mode `6fd3a0 <=1`; HOST action4 reaches `4c58e4..4c590c`. |
|`4c5902..4c590c` | Sets EDX32/EAX20, CALL`4a6a10`, bytes`e8ff10feff`. This is the only direct32 CALL and is shared by HOST and CLIENT branches. |
|CLIENT `4c59b9..4c59d5 →4c5a1f →4c5902` | Published request32 takes the same CALL with input ESI0. It replies/returns without needing new permission. |
|`4c5911..4c5923` | Original queue-reset helper `42d800`, return action4 and epilogue. Native writes to each car's`+2c4` are preserved; no invented label such as arrest/finish is assigned to that field. |
|`4c64e0 →4c650c →4c5560`, CALL`4c556e(120,7)` | Common teardown after exiting world loop. Existing NET-2R bilateral Finish7 admission remains necessary and unchanged. |
|`4a6a10`, `4a6c40`, `4a60e0`, `4f7030`, `4f6640` | Original barrier, callbacks, four-byte control payload and length-framed send/receive paths. HOST pending wait`4a6ab0` needs the receiver's original ACK publication; native ACK-consumption branch`4a6b60` distinguishes ACK from timeout. |

No automatic application of NET-2P/R/S rules is assumed. NET-2P/R concern the
later `(120,7)` common teardown, and NET-2S concerns `(40,33)` after Race Summary.
Here the unique `(20,32)` action4 coordination happens **before** teardown7;
there is no demonstrated33/34/35 dependency. HOST clock freezing follows VM
retention; CLIENT's progressing clock and active receiver support the asymmetric
causal order. Barrier timeout clock units128Hz are not the64Hz race-world step.

## Minimal experimental correction

`experiments/net1/barrier_admission.h` adds exactly one rule after the unchanged
19 prior rules: `{0x4c590c,20,32,1,false,CallKind::EarlyQuit32}`.
The explicit translated-call RAII scope captures HOST/native action4 and mode
conditions before the original CALL. No x86 return address is read/fabricated.
The unmodified pending-admission guard still requires the matching application,
CPU/thread/FS/frame, correct PC/role/arguments, live original TCP peer, pending
ACK, noncancelled context, VM ownership, depth exactly1 and real contenders.
Safe graphics retirement and FIFO release/readmission are reused unchanged.

CLIENT action0 at the shared32 CALL does not receive a valid new scope. Other
callsites, phases, modes or actions cannot gain permission. No ACK, native
message, key state, clock, timeout, sleep, physical state or relay byte is changed.

The separate reproducible adapter transforms only `nfs3hp.30.cpp` in a new
verified overlay. Its wrapper encloses the exact original CALL; three bounded
post-return observations at`4c5911/4c591b/4c5923` record native continuation.
All original instructions and other overlay files remain identical. CMake's
new option defaults OFF and requires the verified NET-3A profile. Stable and
prior experimental binaries are not rebuilt. Policy diagnostics use schema7,
append phase32/counters and expose `hostEarlyQuit32`; old indices remain stable.
These are counts/milestones, not per-draw traces.

## Reproducible validation and limits

Ignored evidence is under `local/net3a-review-v1/`; no Safari logs are committed.

| Check | Result / scope |
| --- | --- |
|Prior policy, retained dependency |20/20 pairs: HOST depth1 with six original reply bytes and real contender; at least512 further native pending polls, no HOST callback32 or request7. CLIENT returns32 then waits7. The controller deliberately ends these blocked tests. |
|Candidate |20 retained +20 normal pairs;160 original barrier completions/callbacks total, `[32,7]` on both endpoints. HOST naturally consumes ACK32 and ACK7; CLIENT sends the original replies; both return4 and complete original input teardown. No timeout/inactive exit. |
|Negative controls / ABI |Wrong site/kind/timeout/phase/action/mode/role; wrong CPU/thread/FS/frame, no owner/contender, recursion, satisfied ACK, cancellation/termination and peer/session validity. Full CPU and280-byte guest-stack preservation across handoff; native clock unchanged. No fabricated ACK or reply. |
|Historical NET-2H/I/J/K/L/M/R/S |320 fresh pairs;1,680 original completions and callbacks. Includes startup, Runtime8, Continue, both Finish7 orders and Summary33. NET-2N/O/Q are documentary Safari evidence, not separate executable harnesses. |
|Shared CPU |17 fresh Node/WASM probes pass NET-1 ABI/address/connect, lobby/transition, FIFO, pause input, threads/TLS/context ownership, ranges/protection, config/video/Fog/textures/Modern APIs/defaults and automatic-role guest contracts. |
|JS / transport |Eight JS suites pass storage/launchers/download/Fog retirement/default roundtrip/query handling; both legacy and neutral automatic-role relay suites pass. Real preview relays are preserved. |
|Python |76 checks pass native PE bytes, exact guard extension, reversible profiles, old/candidate causal evidence, historical NET/config/video/Fog/resource contracts. |
|Safari GPU |Existing contracts, THRASH driver/fixture/pattern and mode probes pass; all29 historical THRASH RGBA sample records equal the prior NET-3 baseline. Covers formats, alpha/depth, Fog, lines, LFB/finish and640/720/1080 transitions. Not full game-frame or Windows parity. |
|Build / preservation |Fresh full experimental build/link succeeds.99 existing protected artifacts (including the requested79 and later previews) and all8 foreign files retain their hashes. HEAD/index unchanged; no user database opened. |

Reproduction commands (SDK environment and repository-local Emscripten caches):

```sh
node scripts/run-net2h-paired.cjs build/net3a-old-policy-v1/net2h_paired.js build/net3a-early-quit-fixture-v1 local/net3a-old-reproduction 20 --automatic-roles --expect-host-blocked
node scripts/run-net2h-paired.cjs build/net3a-candidate-v1/net2h_paired.js build/net3a-early-quit-fixture-v1 local/net3a-candidate-reproduction 20 --automatic-roles
```

Do not rebuild the prior-policy binary with the new header: it is the retained
pre-correction reference. The fixture manifest fingerprints its original
instruction source and generated harness. Candidate and historical harnesses
use new build/output directories, leaving previous evidence intact.

Harness boundaries: two separate processes/VMs, receiver threads, existing
virtual TCP and original EA functions are real. HOST action4 and CLIENT action0
are declared frontend **arguments**, not an automated dialog. Whole original
`4c5720` runs with valid empty input/reset queues and two representative car
records, then the harness invokes original `4c5560`. The intervening full
frontend/world/audio/loaders are not replayed; two logical barriers per pair
are not a complete UI/session-lifecycle simulation. Test-only cancellation and
no-contender probes can increase scope counts; native paired returns remain
exactly one32 and one7 per endpoint. Synthetic graphics-retirement checks test
ownership; the independent Safari probes supply actual GPU evidence.

## Files and isolated preview

Production changes for this increment: `experiments/net1/barrier_admission.h`,
`CMakeLists.txt` and `cmake/Web.cmake`. The existing NET-3 relay/role, renderer,
mutex/FIFO, physics/timing and persistence implementations remain unchanged.

Reproducible adapters/tests: `scripts/prepare-net3a-early-quit-profile.py`,
`scripts/prepare-net3a-early-quit-fixture.py`, `experiments/net2h/CMakeLists.txt`,
`tests/net2h_paired.cpp`, `scripts/run-net2h-paired.cjs`,
`tests/test_net3a_profile.py`. Existing NET-2R/NET-3 assertions retain exact
historical rules/guard-body comparisons while explicitly excluding only the
new audited rule. Staging adds accurate NET-3A metadata. This report and the
NET-3 report record acceptance boundaries.

Build: `nfs3-net3a-early-quit-preview-20261111T163058Z`.

One shared URL (no `netRole`):
<http://127.0.0.1:8001/glide3-game-preview/nfs3-net3a-early-quit-preview-20261111T163058Z/nfs3hp.html>

Temporary MEMFS only; no IDBFS mount/import/write. Existing relay8003 supplies
automatic roles; old relay8002 and principal URL remain untouched.

### Manual test procedure (now accepted for the tested paths)

Open the shared URL in both instances. Create/Join with the same original
TCP/IP flow and enter a race. On HOST use **Esc → Quit → Yes once**. Observe
whether both leave the race and which original screen each reaches; download
both logs after the transition or first remaining wait. Return the HOST and
CLIENT logs with those two screen descriptions. No markers, console, manual
clocking or completed race is required.

Acceptance requires original callback32/ACK consumption/HOST return, original
Finish7 request/reply/returns on both endpoints, and responsive visible screens.
Any future wait must be reported by its PC/state, without extending admission.
The subsequent user acceptance confirms lobby return for the tested early-Quit
paths; it does not establish general disconnection/reconnection semantics.


## Safari acceptance — joint NET-3 / NET-3A closure

The user confirms that the test succeeded in two real Safari instances:

* Automatic HOST/CLIENT selection works from one URL without role parameters.
* Original Create/Join and race entry work.
* `Esc → Quit → Yes` works when initiated by HOST and when initiated by CLIENT.
* Both can return to the lobby and repeat the tested lifecycle several times
  without blocking.
* The user reports original barriers and native returns complete, with no
  timeouts or admission drops in those successful logs.

This is manual functional acceptance of the tested early-exit lifecycle, in
addition to the separate controlled Node/WASM proof of HOST32 retention and its
minimal correction. The closing request supplies the user's acceptance and log
summary, not additional final-session files. Therefore no new event timestamps,
per-role ACK counts, iteration count or packet trace is claimed as independently
read here. The original complete failure logs retain their hashes above.

The CLIENT-initiated success does not authorize CLIENT32 admission: the only new
rule remains HOST action4 at `0x4c590c(20,32)`. No broader wait or callsite is
added. General multiplayer recovery, all modes/tracks/settings and the earlier
Hot Pursuit/Race Summary asymmetry are not exhaustively validated by this test.

The joint checkpoint includes source, adapters, tests and documentation only.
Final checks reuse the valid360 paired candidate/historical runs and prior GPU
results where their inputs are unchanged, and re-run the relevant final probes.
All99 protected artifacts and8 unrelated files are hash-checked; the NET-3A
preview is additionally checked against its staged manifest. No existing saves,
IDBFS data, stable URL, preview or log is modified or deleted. Only a normal
fast-forward push to the expected `origin/port-web` is authorized.


Final closure checks pass76 Python tests,17 CPU/WASM probes,8 JavaScript suites,
2 relay suites and a native role-state unit. A fresh repetition of20 retained
and20 ordinary paired Quit32/Finish7 sequences also passes, with the original
callbacks, ACK consumption and native returns. Compilation is already current;
no stable build or preview is regenerated. The exact24-file joint inventory is
recorded in [NET-3](net3-automatic-role-selection.md#joint-checkpoint-inventory-and-final-checks).
The reused historical320 pairs and29 GPU sample matches retain unchanged
production inputs. This closure adds documentation only, not new behavior.
