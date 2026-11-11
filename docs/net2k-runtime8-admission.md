# NET-2K: scoped native runtime barrier8 admission

Baseline: `bc0ec6e56afc4756eaa4cdd797607aed69c79cab`, branch `port-web`.
The [NET-2J diagnosis](net2j-escape-runtime-diagnosis.md) established bilateral
VM retention before the multiplayer pause menu. This increment implements only
the newly authorized runtime CALL `0x4c56c7 -> sub_4a6a10(30,8)`. The twelve
NET-2I startup rules and their native messages remain intact.

## Production policy and invariants

`experiments/net1/barrier_admission.h` adds exactly one rule, both roles,
timeout argument30 and identifier8. It requires an explicit host C++
`CallKind::Runtime8` scope. A default startup scope at that address is invalid;
a Runtime8 scope at a startup/unknown address is also invalid. The new profile
emits this explicit kind only around the pinned original CALL `4c56c7`.

The existing identity checks bind application, exact CPU object, host thread,
FS, expected frame (pre-CALL ESP minus24), argument and native role/PC. No
x86 return-address slot is read or fabricated. The original native CALL,
termination test, instructions and stack/register operations are preserved.
RAII restores the prior scope, including nested invalid scopes and early returns.

All existing guards remain: mapped frame/connection, two-machine TCP session3,
no native cancellation or translated termination, pending request/ACK, valid
host peer/gate, current VM ownership, depth exactly1 and real FIFO contenders.
The runtime rule additionally checks its native coordination context:

* Captured ECX target is nonzero and matches saved ECX at `[EBP+12]`.
* `7d36c0` is pending; `7d36c8` and `7d36cc` equal the captured target.
* `7d5714` is at/after that target using the native signed comparison.
* Native `560108` is1, as written by the original pre-CALL instructions.

These are reads of the state already established at `4c5695..4c56c7`. No target,
input credit, request, ACK, deadline, pause flag or other native state is written
by the admission policy. The host may enter from the original peer coordination
message; locally pressing Escape is not required on both endpoints.

The actual handoff still calls the existing `handoffQueuedVm` unchanged:
retire the graphics lease while owning VM, release the outer ownership, and
reacquire through existing FIFO. There is no new sleep, timer, pacing rule,
recursive partial unlock or change in mutex behavior. Native shared changes
made by an admitted callback are preserved; CPU and stack are not scratch.
No other runtime caller or barrier9/1,7,10,11,32, etc. is authorized by this
change. Coinciding pending PCs alone cannot authorize admission.

`scripts/prepare-net1-address-profile.py --runtime8-admission` requires
`--common-barrier-admission`. Legacy phase1/host15 policies cannot be stacked
with it. Without this new flag, the reproducible profile still emits exactly
twelve startup scopes; with it, thirteen. The runtime rule also needs its
explicit kind, so merely compiling the header does not enable runtime8 for
other profiles. Prior staged binaries are untouched.

## Controlled Node/WASM results

Final evidence is under ignored `local/net2k-review-v1/` and:

| Variant | Final result directory | Paired repetitions | Original barriers / callbacks |
| --- | --- | --- | --- |
| Actual NET-2K runtime policy | `local/net2k-paired-final-v3` | 20 retention8 +20 immediate-admission cases | 80 /80 |
| Historical NET-2J test-only policy | `local/net2k-net2j-final-v3` | 20 retention8 +20 immediate cases | 80 /80 |
| NET-2H full test-only sequence | `local/net2k-net2h-final-v2` | 20 retention16 +20 twelve-invocation sequences | 520 /520 |
| NET-2I actual production startup policy | `local/net2k-net2i-final-v2` | 20 retention16 +20 twelve-invocation sequences | 520 /520 |

Each retention8 case witnesses six queued original bytes, no consumption,
no callback, depth1 and a queued receiver for at least512 original pending
iterations. It first admits only the client, verifies original request8
publication/consumption and original reply transmission, then independently
witnesses the six-byte reply blocked at the host. Admitting the host executes
its original callback, publishes ACK8, consumes it and returns naturally.
There are no synthetic EA messages or successful network stubs.

The actual production-policy cases record **129 host and124 client handoffs**
across40 independent paired cases (3–4 per endpoint case). `pairHandoffs`
excludes the separate cancellation-unit handoff. Both roles each execute40
matching original callbacks/returns. Host ACK publications/consumptions are40;
client request publications/consumptions are40. Each role sends/receives/consumes
six bytes per case and has zero queued bytes at completion. Cancellation stays0
and native caller ESP/callee-saved registers, whole CPU bytes and280 frame bytes
are checked. Graphics-release-hook ordering and restored ownership pass.
The number of handoffs is contention-dependent, not a Safari prediction.

Controls cover wrong scope kind, unknown/same-PC caller, timeout, identifier,
zero/mismatching target, absent coordination, uncleared suspension flag,
insufficient consumed cursor, saved-ECX mismatch, role/PC, CPU/frame/FS identity,
foreign host thread, recursion2, no contenders, inactive/invalid peer,
satisfied ACK/request, cancellation and translated termination. The new
production case executes38–42 exclusion/invariant checks per process. A real
contender's cancellation remains visible after admission. Default startup
rules still pass their full control suite.

Negative fixtures temporarily arrange and restore exclusion values without
running native protocol instructions in that state. They never complete a
paired barrier. Raw diagnostic scope/return counters in the test include
no-contender/cancellation unit fixtures: in particular an early cancelled native
call also counts as a native return. Acceptance uses the independent matching
publication, consumption and completion records, not a raw scope-exit count.

### Coverage limits

The runtime fixture uses the same28 complete original barrier/framing/receive/
callback functions as NET-2H and the original runtime CALL fragment. It checks
1,515 unique original instruction sequences against the pinned PE-backed image.
The declared established-session/cursor fixture supplies target2591 and its
native prerequisites. It does **not** claim to execute the preceding tag8
cursor negotiation, physical Escape, complete world loop, actual timer thread,
full CRT heap, native menu, Resume or a GPU context. Those states are not
fabricated to claim game progress. Unknown native boundaries remain fatal.

Both endpoints finish the actual barrier in Node; the harness stops at that
component boundary. It cannot establish what the complete game does after
`4c56cc`. Progress through the pause menu and resumption still require Safari.
No physical simulation or race-speed claim follows from these tests.

## Diagnostics for the real preview

The existing `[net2i-barriers]` publication now identifies **schema2**,
`audited-startup-and-runtime8-v2`. Its `runtime8` object separates:
`calls`, `scopeExits`, `handoffs`, original `callbacks`, `requestPublished`,
`ackPublished`, `requestConsumed`, `ackConsumed`, `nativeReturns`, `lastTarget`.
The per-site array contains the twelve startup rules plus `4c56c7`.
A native return or C++ scope exit alone is not protocol success.

The original type4 callback/publication/consumption hooks now retain identifier8
as well. The existing128-event ring, first64 direct prints, first two handoff
records per scope and exact aggregate counters remain bounded. No per-poll,
per-frame or per-draw trace is introduced. Snapshot publication is nonblocking,
reads host diagnostic state only and does not acquire VM. Download uses the
existing periodic JS cache; its click does not enter guest or wait for VM.

Four passive post-call milestones are emitted at most once per runtime scope:

| PC | Observation, not a forced transition |
| --- | --- |
| `4c56cc` | Native barrier returned to its runtime caller; inspect cancellation too. |
| `4c56dd` | Entered the separate native `4f0100` callback wait. |
| `4c56ef` | That callback returned zero and the caller takes its successful return. |
| `4c4dc4` | Reached original pause setup after its flag write. |

These records include actual coordination pending/target/consumed cursor,
native pause words and cancellation. Omitted records must be assessed with the
diagnostic drop counter, not assumed to mean an unreachable instruction.
The NET-2K launcher also passively records at most eight Escape keydowns from
the game canvas, without event consumption, WASM calls or new keyboard behavior.
This closes the earlier browser-event timestamp gap while keeping browser and
native evidence distinct. Existing pause/input, transport and transition
snapshots identify any later different wait. Observer reason4 still means
hidden page, whereas reason3 means pause.

## Other checks and build

Recompiled Node regressions pass: NET-1 guest/address/connect, NET-2A lobby,
historical bounded NET-2B/C/E/F, Glide3 ownership/threads, FIFO, pause input,
memory ranges, video, configuration and Fog. The real loopback relay suite,
temporary/persistent launcher, persistence controller and reliable log-download
suites pass. Storage tests use isolated doubles, not real user databases.
Python checks pass for the old NET-1/NET-2I/NET-2H/NET-2J fixtures and six new
NET-2K profile/byte/result checks. The historical test-policy variants retain
their own assertions; new coordination guards are tested only in production
policy mode. No prior oracle was weakened to make a production case pass.

Full game compilation and link pass. Existing pthread/growing-memory and large
asset-package SDK warnings remain. No new browser/GPU execution is claimed;
the renderer, shaders, native protocol, VM/FIFO implementation, physics,
timing and user-storage sources remain unchanged. Technical release-hook
ordering is not a new GPU image-equivalence test.

Build: **`nfs3-net2k-runtime8-preview-20261110T122646Z`**.
Build/profile: `build/web-net2k-v1`, `build/net2k-runtime8-profile-v1`.
Runtime harness: `build/net2k-runtime-fixture-v1`, `build/net2k-paired-wasm-v1`.
Source/artifact correspondence is recorded in the new preview manifest.

Host:
`http://127.0.0.1:8001/glide3-game-preview/nfs3-net2k-runtime8-preview-20261110T122646Z/nfs3hp.html?netRole=host`

Client:
`http://127.0.0.1:8001/glide3-game-preview/nfs3-net2k-runtime8-preview-20261110T122646Z/nfs3hp.html?netRole=client`

This is one new independent preview, temporary MEMFS only. No IndexedDB
mount/import/write, saved-data migration or stable URL/artifact replacement.

## One manual two-Safari acceptance session

1. Close previous NET sessions to release relay roles. Use the same original
   TCP/IP lobby flow and host `10.0.0.1`, then enter a race on both endpoints.
2. Confirm both progress for a few seconds. On **CLIENT only**, press Escape
   once to match the endpoint whose native intent was captured in NET-2J.
3. Report whether the original pause menu appears and what HOST displays.
   Distinguish a responsive native pause/wait from an unresponsive last frame;
   do not assume the other endpoint must keep simulating during a shared pause.
4. If the menu is usable, select its existing resume option and observe both
   endpoints for a few seconds. Download both logs before reloading. If a new
   wait freezes instead, allow about ten seconds, download both and stop.

No complete race, marker, console, manual clock or second Escape is required.
Keep the files identified as:

* `nfs3-net2k-runtime8-preview-20261110T122646Z-host-browser-log.txt`
* `nfs3-net2k-runtime8-preview-20261110T122646Z-client-browser-log.txt`

Safari may initially suggest the same build-based filename; rename copies to
identify endpoints. Need matching runtime8 publications/consumptions/returns,
actual handoff count at each endpoint, post-call milestones and final screen/
responsiveness. If another original control barrier (e.g.9/1) or callback wait
is reached, document it without broadening admission. **Barrier8 success alone
does not validate the full pause/resume flow.**

## Files and integrity

* `experiments/net1/barrier_admission.h`: explicit runtime scope, guards and
  bounded identifier8/post-call evidence; existing retirement helper unchanged.
* `scripts/net2i_profile.py`, `prepare-net1-address-profile.py`: opt-in pinned
  runtime CALL and passive milestones, preserving all original instructions.
* `scripts/prepare-net2h-paired-fixture.py`, new
  `prepare-net2k-runtime-fixture.py`, `experiments/net2h/CMakeLists.txt`,
  `scripts/run-net2h-paired.cjs`, `tests/net2h_paired.cpp`: actual-production
  runtime fixture, negative controls and separately measured paired handoffs.
* New `tests/test_net2k_profile.py`: exact scope extension, manifests, native
  bytes and original publication/consumption acceptance.
* `cmake/Web.cmake`, `experiments/modern-glide3/game_preview.html`,
  `tests/glide3_temporary_launcher.cjs`: isolated notice and bounded passive
  Escape evidence; cached export and MEMFS preserved.
* This report and the status link in `docs/net1-websocket-lobby.md`.

All64 previously checked artifacts and the eight unrelated files retain their
hashes. Of318 NET-2I production-source fingerprints, only the authorized policy
header, launcher and web profile notice differ; all shared protocol, FIFO,
graphics, physics, clocks and storage sources match. Earlier pending work is
retained, HEAD stays `bc0ec6e`, and the index remains empty. No cleanup, commit,
push or installed dependency is part of this increment.
