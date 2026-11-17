# NET-4D3 — Experimental browser readiness admission

## Status and acceptance boundary

The two audited readiness admissions are integrated into a **default-OFF,
separate MEMFS Glide3 profile**. The stable NET-3A policy is unchanged. Sessions
with two machines delegate to it, including in the experimental profile.

The actual new runtime header passes its own N=2,3,4,8 A/B/C matrix and a second
whole native Start in the same prepared session. The accepted NET-4D2B matrix
and lifecycle regressions also pass. Safari GPU regressions preserve the
measured reference results. The packaged game is compiled/linked separately.

**Three-Safari readiness and all subsequent N-machine loading/racing remain
pending manual acceptance.** No new admission was added to car/resource,
scene/input, pause, Continue, Quit, Finish or results calls.

Published base is still `port-web`,
`2aebc321510ad853b75c0c28bcc7e7c9cdb8181b`.

## Exact admission contract and browser adaptation

The original executable is the same Modern PE, SHA-256
`240a083a78ac3b836f0bdf3fe643a1c6568c12eefa5a186a2f6edd808596dca6`.
Native audit, resource bootstrap and per-peer semantics are retained from
[NET-4C](net4c-n-player-race-sync-audit.md),
[NET-4D1B](net4d1b-native-frontend-bootstrap.md),
[NET-4D2](net4d2-n-player-vm-admission-harness.md) and
[NET-4D2B](net4d2b-client-vm-admission-harness.md).

| Role | Authenticated original CALL | Arguments EAX,EDX | Exact waiting PC |
| --- | --- | --- | --- |
| HOST | `49acb1` | 60,1 | `4a6ab0` |
| HOST | `49acc0` | 30,1 | `4a6ab0` |
| CLIENT | **Only** `49acc0` | 30,1 | `4a6b87` |

These wrap the actual CALLs inside whole `sub_49abd0`; `4a6b87` is not itself a
CALL site. The timeout argument and native 128 Hz deadline computation are not
changed. Type4 request/callback/ACK instructions remain original.

All new admissions require:

* Explicit non-nested scope; same application, CPU object, thread, TLS and saved
  native frame. Invalid inner scopes mask outer scopes without resetting their
  first-leg evidence. No x86 return address is read or invented.
* Original TCP provider 2, established session 3, Client-Server topology 1,
  cancellation clear, real bounded N=2..8 and unchanged native membership.
  Player-slot mappings must identify each active native machine exactly once.
* HOST local machine 0, actual ESI peer 1..N−1, that peer's live aligned bounded
  native connection pointer, clear gate and pending ACK; all corresponding
  native HOST connection records must be distinct and live.
* CLIENT local machine 1..N−1 and the original live HOST connection at `7a22e8`.
  The first native request must have been published from that connection,
  consumed, responded to and returned. The second request must still be pending;
  its original callback may be in flight but not yet have published.
* Held VM owned by the registered original main context, depth exactly 1 and
  actual contenders. Receiver callbacks never gain permission to yield by
  matching a PC, phase number or bytes queued alone.

### Differences from the harness, explicitly resolved

1. **Main entry identity.** Node's component entry is `600000`; the browser uses
   original `4f7fa0`. The profile binds the real application, main FS and host
   thread in `entryWithAttach`, immediately before original entry execution.
   Activation requires held execution ownership and `pauseaudit::entry()` equal
   to `4f7fa0`. Admission independently checks the actual mutex owner/entry,
   rather than rewriting a snapshot to appear to match the test entry.
   `WinApplication::executeThread` installs the entry ThreadScope before running
   the guest; `Mutex::lock` records that entry on outer acquisition.
2. **Lifecycle.** The first audited CALL starts a new local diagnostic epoch;
   the second closes it. CLIENT's first callback can precede its first scope,
   so the browser retains cumulative original callback/publication serials and
   derives a baseline from the actual already-published request. First consume,
   response and return are witnessed in the original code. A completed epoch
   freezes its report, and the next genuine first CALL resets its evidence.
   No serial/epoch is written to guest memory or sent over EA TCP. Node repeats
   whole Start twice and verifies epoch2 with fresh per-leg counts, without
   rebuilding a roster or writing ready flags.
3. **Termination metadata.** `Thread::terminate` and `WinApplication::terminate`
   legitimately set `CPU.terminate` during a release. Architecture comparison
   ignores only that runtime control flag in a **local copy**, leaving the
   actual flag untouched. Live-thread stack bytes are still checked. A thread
   already terminating is not subjected to another stack read. Pure CPU-copy
   controls prove this tolerates termination but rejects a changed EAX; they
   are not injected native cancellation or EA messages.
4. **No live test controls.** Mode A/B/C setters, lazy test-main binding and
   synthetic guard projections are compiled only into the separate harness.
   Browser activation is explicit in this profile, with no launcher toggle or
   exported API to hot-enable the harness policy.

### Unchanged ownership and protocol

The actual handoff is still `net1::barriers::detail::handoff` in `guest.cpp`:
existing execution-release graphics retirement, controlled release and FIFO
readmission. No concurrency algorithm is duplicated. Current CPU architecture
and 28 native barrier-stack bytes are compared across a live handoff; legitimate
shared ACK/request/cancel changes are not restored or overwritten.

Outside the two scopes, when disabled, and for machineCount2, the code calls
the original `net1::barrierAdmission`. Other existing callsite-specific guards
remain intact. The new code reads native tables and publishes only C++ observer
state. It never writes messages, ACKs, player records, gates, clocks or physics.

## Files and activation/isolation

Existing files changed only for this opt-in integration:

| File | Purpose |
| --- | --- |
| `CMakeLists.txt` | Default-OFF `NFS_NET4D3_READINESS`; requires the explicit NET-4B/NET-3A temporary profile, verifies the generated overlay and supplies private target flags/includes. |
| `cmake/Web.cmake` | NET-4D3-only instructions overriding the earlier lobby-only notice. |
| `experiments/modern-glide3/game_preview.cpp` | Bind the actual main context under the new compile-time flag. No renderer change. |
| `experiments/net1/guest.cpp` | Conditional profile notice and addition of the new published observer to the existing barrier snapshot; all transport/relay code unchanged. |
| `scripts/stage-glide3-game-preview.py` | Explicit readiness-only manifest, provenance and three-endpoint/MEMFS checks. |

New files: `experiments/net4d3/{admission.h,CMakeLists.txt}`,
`scripts/{prepare-net4d3-profile.py,prepare-net4d3-fixture.py,run-net4d3-race.cjs}`,
`tests/{net4d3_race.cpp,test_net4d3_profile.py}` and this report.

The adapter derives a new ignored overlay from the accepted NET-3A profile.
Only parts25/27 change: two explicit scopes, two pending hooks and passive
native checkpoints. A regression strips those additions and requires the
remaining translated source to match the original overlay exactly. No manual
editing of generated C++ or change to the native CALL encoding is involved.
The verified final overlay is `build/net4d3-readiness-profile-v6`.

The default option is OFF. Disabling it means using the stable profile/build;
there is no unsafe mid-barrier policy switch. Neither the old NET-3A overlay nor
the accepted NET-4D2/2B harness implementation is modified.

## Automated evidence

Final local evidence is under `local/net4d3-review-v1/`:

| Suite | Result / scope |
| --- | --- |
| Accepted NET-4D2B A/B/C, N2/3/4/8 | All12 scenarios pass with unchanged artifacts. |
| Actual NET-4D3 runtime header, A/B/C, N2/3/4/8 | All12 pass; A reproduces the first HOST stall, B the second CLIENT stall, C returns 1 on every endpoint after both original barriers. |
| Actual runtime, repeated whole native Start, N3 | Pass; epoch2, fresh two calls/two exits and per-peer per-leg ACK counts. This is a component lifecycle test, not a race→lobby→race test. |
| HOST/CLIENT guard controls |11 rejected guard projections plus four actual guard calls per admitted harness actor: different CPU object, invalid inner scope, recursive ownership and reentry. Epoch/call counts remain unchanged by the invalid scope. |
| NET-2H/I/J/K/L/M/R/S + NET-3A |36 paired lifecycle scenarios pass, including pause/Continue/Quit/Finish and prior negative controls. |
| Roles/transport/lobby |NET-1/NET-3/NET-4A suites, six three-guest transport scenarios, and original native lobby leave/rejoin baseline pass; live relay not used for harnesses. |
| CPU/WASM |15 relevant probes plus MEMFS pass. VM/FIFO, pause, Glide3 threads, roles and Winsock are freshly linked from the new game build; unchanged API/range/config/texture/Fog/audio/lobby/transition probes are reused. |
| Python |74 NET/profile tests plus13 resource/video/Fog-menu/graphics-default checks pass. CMake tests execute accepted/rejected isolation configurations. |
| Launcher/storage/download |Eight JS suites pass with isolated doubles: no real browser database is opened; complete Unicode/failure log export, Fog, fullscreen and preference preservation remain covered. |
| Real Safari GPU |Contracts, real-driver initialization, fixture, pattern, video modes, serialized state and Draw-sampling contracts all pass. |

With the actual runtime header:

| N | A: HOST scopes | B: HOST scopes | C: scopes on every endpoint | C HOST original ACK consumption |
| --- | --- | --- | --- | --- |
| 2 |2/2|2/2|2/2; Start1 everywhere|2 |
| 3 |1/0|2/1|2/2; Start1 everywhere|4 |
| 4 |1/0|2/1|2/2; Start1 everywhere|6 |
| 8 |1/0|2/1|2/2; Start1 everywhere|14 |

Each active peer has exactly one original ACK publication/consumption per leg;
each CLIENT has one original callback/publication/consume/reply/return per leg.
The existing runner checks actual source connection mapping, independent TCP
stream bytes/hashes, request/reply counts, queues and original return paths.
Prepared native session/options/player bytes agree across A/B/C. No native
timeout, cancellation or inactive-peer return is used to obtain success.

GPU evidence uses the separately built probe with the final rebuilt core:
`nfs-glide3-net4d3-regression-20261113-v2`. Comparison against the accepted
`nfs-glide3-1080-probe-20261102-v1` gives exactly equal 29 driver RGBA records,
29 ARGB1555 samples, 42 ARGB4444 samples, 19 line samples, 67 Fog samples and five
native-quad samples. These are exact measured sample comparisons, not complete
game-frame or Windows-parity proof. Serialized-state/FIFO-related probes do not
replace the pending actual three-Safari handoff validation.

New full Release game compilation and linking pass. An initial header export
was multiply defined across translated TUs; it is now harness-only. The browser
uses the existing combined snapshot export. No linker error was suppressed.

## Preview, package and real Safari startup

Final build: **`nfs3-net4d3-readiness-preview-20261113T123813Z`**.

<http://127.0.0.1:8001/glide3-game-preview/nfs3-net4d3-readiness-preview-20261113T123813Z/nfs3hp.html>

This is a separate directory, **temporary MEMFS only**, without IDBFS mounting,
restoration, migration or save import. It uses the accepted
`local/web-data-glide3-five-fog-v1` resources. The original nglide DLL, glide3x
file and thrash.ini are present at their real guest paths, not fabricated module
files. The data package remains 480,371,584 bytes, matching the accepted bundle.
HTTP/artifact lengths, cross-origin isolation and the manifest are checked.

Real startup evidence and one menu image are kept under the owned Safari
startup label in `local/glide3-feasibility/menu-query-comparison/`. Only Start
and one normal Escape after proven intro progress are supplied; no menu/lobby
navigation or race is performed. Startup requires successful `bindLibraryPath`
for `drivers\\nglide\\voodoo2a.dll`, actual profile binding at entry `4f7fa0`,
and the rendered original Game Setup menu. Safari results are reported only
after observing that execution, not inferred from compilation.

Final Safari observation (`net4d3-final-startup`, 2026-11-13 UTC):
`12:46:42.978` binds the real nglide path; `12:46:42.980` activates NET-4D3 at
original entry `4f7fa0`, FS `101f000`; `12:46:48.797` opens original `main.mnu`.
The final inspected image shows Game Setup. Three stable five-second menu
windows record 960 presentation requests in 15 seconds; this is liveness evidence,
not unique-frame FPS, a race-speed measurement or a comparison of performance.
Canvas 640×480 here is the original menu mode, not proof of race resolution.
Storage is false/unmounted. The independent clock observer reports outside
race with zero valid race seconds. The new published state is mode 2, bound=true,
epoch 0, calls 0, exits 0 and grants 0: browser activation is observed, but the
readiness admissions themselves await the three-Safari test.

An earlier intermediate build (`20261113T122715Z`) also reached that menu and
is retained, but the URL above supersedes it for manual testing after the
termination-comparison refinement. No earlier preview is overwritten.

## Diagnostics and manual acceptance criteria

The existing `[net2i-barriers]` published object now contains `net4d3`:

* Bound main entry, local machine, native HOST role (`-1` before observation),
  active count and native slot mapping; local epoch, readiness calls/exits.
* HOST per-leg/per-peer ACK publication and original clear counts; CLIENT
  publication/callback serials, epoch baseline and native consume/reply/return.
* HOST/CLIENT grant/rejection counters and bounded original-call/request/ACK/
  response/return events. Snapshot serialization uses cached/atomic data and a
  try-lock, never a guest-VM acquisition.

Grant/rejection counters are cumulative for the document; readiness calls,
exits and ACK arrays describe its latest local epoch. The client serial/base
fields expose their original callback progression rather than hiding repeated
callbacks behind the per-leg presence fields.

The small event history is best effort and bounded; exact summary counters are
retained independently. Event history alone is not a lossless packet trace.
Existing transition/transport snapshots provide current native PC, expected ID,
VM owner/depth/contenders, queued TCP bytes, recv/select progress and native
clocks. Historical transport wait stage4 is not presented as a current lock PC.
No draw-call or triangle logging is introduced.

Old `handoffs` counts the stable policy only; new grants are in `net4d3`.
`calls=2`, `exits=2` or `closed=true` alone are insufficient for acceptance:
require the original per-peer/per-leg ACK/response evidence and zero native
timeout/cancel/inactive outcomes. The barrier itself returns void. Separate
readiness counters prevent a later resource wait from obscuring this result.
Individual fields are atomic, but this is not a transactional whole-VM snapshot:
an observation during epoch initialization can reflect a transition. Confirm
completion with repeated stable epoch summaries plus the native milestones,
rather than treating one live aggregate as an atomic success record.

## Relay and one manual test

Port 8004 is verified listening with command `node experiments/net4a/relay.cjs`:
the existing explicit three-endpoint service. No relay code, live service or
default two-endpoint relay is changed/restarted. If that service is not running
later, start it from the repository with:

```sh
node experiments/net4a/relay.cjs
```

The HTTP server remains at 127.0.0.1:8001. The relay is
`ws://127.0.0.1:8004/net1`; native HOST address remains `10.0.0.1`.

1. Open the **same final URL** in three independent Safari documents, without
   `netRole`. Start each game. Distinct native player names HOST/CLIENT1/CLIENT2
   are useful for identifying the lobby; changes are temporary in this preview.
2. HOST uses original TCP/IP Create Game, **Client-Server (2–8 players)**.
   CLIENT1 and CLIENT2 join at `10.0.0.1`. Check all three participants in the
   original lobby before proceeding.
3. Choose valid original race options. Prepare the CLIENTS with the original
   Ready/Start control, then attempt Start once from HOST. Observe the next
   screen; do not repeatedly retry or add diagnostic markers.
4. Download all three logs while the resulting state is still present. Label
   them **NET-4D3-HOST**, **NET-4D3-CLIENT1**, **NET-4D3-CLIENT2**. Return those
   files and any useful image of a remaining wait/different final screen.

A later Synchronizing/loading wait is possible. Record its real PC/callsite,
expected phase, owner and transport state before considering another correction.
If driving is reached, report it as an observation; no complete N-race acceptance
is inferred. No artificial packets, ACKs, states or pacing are authorized.

## Remaining gates and preservation

The current admission does not cover `49bab0` car barriers15+i/23+i,31 or any
later indexed/resource/runtime lifecycle. Their existing two-machine/index
guards remain. Other possible limits include loader contracts, actual GPU
retirement under three independent games, concurrent departure/cancellation
and native membership change during Start. The startup identity snapshot is
intentionally fail-closed on change; no untested dynamic-removal policy is added.
Browser relay capacity remains 3, even though the test-only N relay covers 8.

The 114 protected artifacts, stable Glide2/Glide3 builds, earlier NET previews,
eight unrelated files and all pre-existing source outside the five listed
integration files retain their hashes. No saved data or native reference
resource is modified. No cleanup, commit or push is performed.

There is no known compilation or tested-context safety impediment to the
initial three-Safari readiness test. **Its results, later loading and all
three-machine race/lifecycle claims are still pending the user's logs.**
