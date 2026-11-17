# NET-4B — Native Client-Server lobby with three endpoints

## Result and acceptance boundary

Base: `port-web`, `2aebc321510ad853b75c0c28bcc7e7c9cdb8181b`.
The pending [NET-4A transport](net4a-three-endpoint-transport.md) is retained.

**Five isolated HOST + two CLIENT Node/WASM lifecycle tests pass:** native
Create, both original Join calls, simultaneous three-machine membership,
CLIENT1 leave, continued CLIENT2 membership, and CLIENT1 rejoin. Each lifecycle
checks repeated coherent snapshots for about one second in each of the three
stable states. Exact session bytes, excluding the native recipient-local machine
word, and exact option bytes agree. No EA packet, ACK, machine or player record
is constructed by the harness.

This is native **machine/session/options** coverage, not acceptance of the
complete three-player graphical lobby. The harness does not load the frontend's
car metadata/resources or execute its player-record builder. Its player records
remain unpopulated, explicitly reported as outside coverage. Three Safari
instances must verify the visible names, player rows, leave/rejoin and continuity.
No three-machine race, startup barrier or simulation is attempted or claimed.

No new production defect requiring a VM/admission change was demonstrated.
The only executable production change for this increment is an opt-in selection
of the three-endpoint relay on port8004. Native EA routines and VM policies are
unchanged. The default two-endpoint profile remains on8003 (legacy NET-1 on8002).

## Native audit and observed flow

Source: verified Modern translation
`build/modern-glide3-game-generation-1080-v1/nfs3hp.*.cpp`, compared instruction
by instruction against the read-only local Modern executable SHA-256
`240a083a78ac3b836f0bdf3fe643a1c6568c12eefa5a186a2f6edd808596dca6`.
The generated harness fixture records its instruction/input/output fingerprints.
See [NET-4 topology audit](net4-multiplayer-topology-audit.md) for the original
mode selector and the independent eight-machine capacity versus transport limit.

| Stage / native location | Contract and evidence |
| --- | --- |
| Provider registration `49f150`, Create `49e5f0` (`.25.cpp`) | Executes actual provider registration and TCP Create with kind2. Client-Server topology1 is the original default; original Create advertises capacity8. HOST listens through `4f7450`/`4f6490` at the native port9803. |
| Automatic roles `49e6e8`, `49e800`, `49ef95` | Existing NET-3 checkpoints select HOST/CLIENT/release from native Create/Join/cleanup. Each process retains its own role state. The relay's NET-4A profile supplies three distinct endpoints; `10.0.0.1` remains the HOST alias. |
| Join `49e9d0`, converter `49ea70`, `49e800` | Actual provider setup, validated `inet_addr` ABI adapter and whole Join function run. Both clients return1 only after natural session receipt and version checks. No successful test stub replaces Join. |
| Accept / membership `4f68c0`, `49f4b0`, `49eae0`, `49efb0` | Original worker handles multiple sockets; pending connection names enter the native queue, HOST polls it and allocates separate108-byte native connection records. Slots are not a singleton CLIENT. HOST reaches count3. |
| Publication `4a66c0` (`.27.cpp`) | Rebuilds the124-byte session at`7a2214`, scans seven connection slots, writes per-recipient local index at`4a6896`, and sends via`4a60e0`. Options are published by`49aa80`. |
| Wire / receive `4f7030`, `4f6640`, `5126f0`, `4a6440` | Original framing and callback dispatch run over actual installed Winsock wrappers, Emscripten WebSocket and the real local relay. On CLIENT, native types0/1/2 reach their actual version/session/options handlers. This is not merely delivery to a transport queue. |
| Session callback `4a68d0` →`4a69be` | Copies the original124-byte record and sets the native session latch. The harness checks the latch at the post-handler boundary and counts applied sessions. Join passes its actual`49e91f` wait and reaches`49e970`. |
| Original full leave `4a65e0` | Calls the native TCP shutdown path`4f5280`, provider cleanup`49eed0`, queue/session cleanup and phase setter. Calling provider cleanup alone is **not** the frontend's full leave contract. |
| HOST disconnect `49ecf0`, republish `4a66c0` | Natural disconnect processing removes the departed machine and republishes the coherent session to the remaining CLIENT. CLIENT2 stays connected and adopts the new native local index. Rejoin uses the original provider/Join again. |
| Frontend `49a520`, player builder`49a8e0`, player callback`49b310` | These are separate from the machine-session record. The frontend also consumes real car metadata (`439a50` etc.). This asset/UI path is not executed in the isolated harness; the real preview retains it unchanged for Safari acceptance. |

The first three-machine state has local indices HOST0, CLIENT1=1, CLIENT2=2.
After CLIENT1 leaves, CLIENT2 becomes1. On rejoin, native slot reuse can put
CLIENT1 back at1 and CLIENT2 at2. Tests assert unique valid indices and exact
shared records rather than imposing permanent indices or fabricated participant
identity. Native machine names in this fixture are `NET4BHOST`, `P 1`, `P 2`;
these are not evidence that the game has displayed the test process names as
player names. Eight96-byte player records and the124-byte machine record are
never conflated.

### Remaining two-machine assumptions

* Relay/address ownership: addressed by NET-4A's explicit three-endpoint profile;
  default2 remains intact. No new relay or stream-adapter correction was needed.
* Native session: original seven HOST connections/eight-machine session are
  exercised for three machines; no two-client restriction was found here.
* Existing Join admission at`49e929`: already works for the actual native Join
  wait, including the second CLIENT. No count guard or scheduling policy is changed.
* `experiments/net1/barrier_admission.h`: retains its two-machine guards and
  audited callsite/index limits. This is a **race startup/lifecycle** limitation,
  deliberately not relaxed to achieve a lobby. Do not press Start Race.

## Harness validity and corrected setup mistakes

`experiments/net4b/CMakeLists.txt`, `tests/net4b_lobby.cpp`,
`scripts/prepare-net4b-lobby-fixture.py`, `scripts/run-net4b-lobby.cjs` form a
separate test target. It uses427 selected original functions and438 registered
entries including explicit boundaries. Generated sources/PE images and evidence
remain ignored under`build/` and`local/net4b-review-v1/`.

Each process owns its own VM, guest threads, native clock, memory and installed
Winsock adapter. Unlike the NET-4A byte-pattern transport test, the harness uses
the actual Emscripten WebSocket API, and **all EA payloads come from native code**.
A MemMap-backed allocation/free boundary is disclosed: it replaces the unrelated
full executable heap bootstrap, tracks allocation lifetime, and does not replace
network/session logic. Other unavailable boundaries abort explicitly. Test
commands release their VM while idle and readmit through existing FIFO; HOST's
controller invokes the original lobby poll. Controller polling/watchdogs are
harness orchestration, not changes to native clocks or production pacing.

Two missing startup preconditions were found and corrected in the harness:

1. The original clock initialization `48eff0(128)` (real caller`4b5ccf`) must run;
   otherwise a native TCP wait divides by the uninitialized frequency. The test
   invokes that initializer, not a clock/frequency write.
2. Original CPU detection `4f1c70` (real startup caller`4a3e07`) must precede it.
   Without it the fixture selected the x87 integer-copy path with the runtime's
   non-pedantic FPU representation. Recorded session tag1 became0 before send;
   the client correctly consumed211 bytes but could not apply a type1 session.
   After executing CPU detection, the original selected copy path preserves the
   bytes and Join completes. No CPU flag, payload, callback or runtime FPU is
   patched. This was a harness startup discrepancy, not proof of a three-player
   production transport/VM defect. Earlier failed evidence is retained.

Likewise, an initial leave test invoked provider cleanup`49eed0` alone and did
not close the native session; it now calls the audited full leave`4a65e0`.
Assertions assuming permanent native machine ordering were corrected to honor
original slot reuse. None of these fixture corrections change game production.

Final successful evidence: `local/net4b-review-v1/stability-run-1` through`-5`.
Each has `three-machines.json`, `client1-left.json`, `client1-rejoined.json`,
`result.json`, per-endpoint native callback counters and relay events. CLIENT1
records two natural Join advances; CLIENT2 one. Both observe at least three
original type1 session applications and type2 option handlers; HOST records the
original disconnect path. The test does not claim client-to-host player-record
publication, UI resource coverage or a full graphical frontend initialization.

## Minimal production / profile diff

* `CMakeLists.txt`: default-OFF `NFS_NET4B_THREE_LOBBY`, requiring automatic
  NET-3 roles, isolated Glide3 preview and temporary storage; flag is attached
  only to the game target, not a default global profile.
* `experiments/net1/guest.cpp`: profile-specific WebSocket URL8004 and explicit
  lobby-only log notice. All other code paths remain unchanged.
* `cmake/Web.cmake`: three-instance instructions and no-race warning.
* `scripts/stage-glide3-game-preview.py`: manifest identifies maxEndpoints3,
  MEMFS, relay8004 and unchanged race admission. Copies only a new preview.
* New harness files above and `tests/test_net4b_profile.py`: profile isolation,
  native setup/full-leave contract and exact shared-record checks.

NET-4A's pending relay changes remain intact. No changes to EA translation,
messages, ACK, barriers, FIFO, graphics retirement, cancellation, register/stack
contracts, physics, clocks, renderer, Fog, saved data or persistence are introduced.

## Verification

* New complete native three-machine lifecycle: **5/5**, with repeated membership
  checks before leave, while CLIENT2 remains, and after rejoin.
* NET-4A adapter/relay transport: **6 scenarios** (automatic, mixed and fixed-client
  overrides, two repetitions), including distinct addresses/streams, isolation,
  bidirectional bytes, credit, disconnect/rejoin and half-close. Original NET-1,
  NET-3 role and default2/explicit3 capacity/Origin suites pass.
* Historical native EA suites NET-2H/I/J/K/L/M/R/S: **32 pairs**; NET-3A automatic
  Quit32 and sequence: **4 pairs**. No historical admission source changed.
* **68 Python network/profile checks** and **10 configuration/menu/video checks**;
  **17 CPU/WASM probes**: VM/FIFO, pause input, threads/TLS/graphics ownership,
  ranges, config/video/Fog/textures/defaults, memory/API, address/connect/roles,
  passive lobby and transition. Fixtures not enabled in the new preview reuse
  their unchanged existing probe artifacts; other targets are freshly compiled.
* Eight JavaScript suites cover launcher, persistence, Fog preference retirement,
  bounded capture and reliable complete log download, without touching user DBs.
* Safari GPU contracts/real THRASH driver/fixture/pattern/video-mode probes pass.
  **29 RGBA sample records match NET-4A exactly**. This is GPU probe evidence,
  not a three-Safari lobby/race or Windows visual-parity claim.
* Complete new Release preview compiles/links; HTTP artifact sizes, manifest,
  relay URL, launcher warning and temporary MEMFS verified.
* SHA-256 checks preserve **99 historical protected artifacts plus5 accepted
  NET-3A artifacts**, all eight unrelated files, prior NET-4/4A files, and existing
  production files outside the four profile changes. No commit/push/cleanup.

Initial test-invocation mistakes are preserved in local evidence: unittest
`discover` was mistaken for a fixture path by a legacy test; running its loader
with a clean argv passes. The inverse-Finish7 scenario does not belong to the
NET-3A Quit32 harness; its actual Quit32/sequence scenarios pass. Optional fixture
probes absent from the new CMake profile run from their unchanged existing build.
No production assertion or failure was suppressed to obtain passing results.

## Preview and single manual lobby test

Build: **`nfs3-net4b-three-player-lobby-preview-20261111T211039Z`**.

<http://127.0.0.1:8001/glide3-game-preview/nfs3-net4b-three-player-lobby-preview-20261111T211039Z/nfs3hp.html>

All three Safari instances use the same URL **without**`netRole`. The preview
uses temporary MEMFS only; it neither mounts nor imports the user's IDBFS data.
The isolated relay is`ws://127.0.0.1:8004/net1`, started with:

```sh
node experiments/net4a/relay.cjs
```

The8004 relay is left available for the manual test; existing8002/8003 and the
main8001 artifacts are not replaced.

1. Open this URL and Start game in three Safari instances. Use distinct player
   names if desired, through the original name screen.
2. In one instance choose original TCP/IP → Create Game → Client-Server
   (2–8 players). The other two use original Join Game, address`10.0.0.1`, one
   after the other.
3. Remain in the lobby. Check all three visible player entries/names on all
   instances. **Do not start a race.**
4. Leave the lobby in CLIENT1 using the original menu, keeping CLIENT2 present;
   then rejoin CLIENT1. Check that CLIENT2 remained usable and three entries
   return on every instance.
5. Download all three logs while still in the lobby. Label them HOST, CLIENT1,
   CLIENT2; return those logs and one screenshot of each final lobby, noting
   any missing/stale name or row. No console, diagnostic marker or race needed.

Safari acceptance remains pending. Any new failure must first be tied to a
specific native callback/state; this increment does not preauthorize wider VM
or race synchronization changes.

## NET-4B-FIX — Packaged startup regression and verified correction

The original `20261111T211039Z` preview is preserved but **superseded for manual
NET-4B testing**. Its compilation, HTTP checks and independent GPU probes did not
exercise the complete packaged game's startup. The user's Safari failure is
valid, and this follow-up adds that missing end-to-end acceptance check.

### Demonstrated cause

The new NET-4B CMake invocation omitted `NFS3_WEB_DATA_DIR`. Its fresh cache used
`local/web-data-fog-advanced`, the historical **Glide2** default. Accepted NET-3A
uses `local/web-data-glide3-five-fog-v1`. Both layers satisfy the existing Modern
and advanced-only Fog resource checks; those checks did not establish that the
Glide3 guest module paths were present.

`WinApplication::bindLibraryPath` (`src/lib/winapp.cpp:176`) requires both a
registered translated library **and** a real non-directory guest file at the
requested path. The registry identity `modern_glide3_thrash.dll` is the logical
translated library name; it is not a request to manufacture a file with that name.
Its guest path is `drivers/nglide/voodoo2a.dll`. The original NET-4B preload package
omits that entire directory. `File::getAttributes` consequently reports error3,
and the intentional assertion at `game_preview.cpp:127` aborts. Removing the
assertion or faking a module would hide the packaging error and is not a fix.

Comparison with accepted NET-3A:

* All **12 linked Modern driver translation sources** match the accepted
  NET-3A manifest fingerprints. No DLL registration, import/export, runtime loader
  or backend implementation correction is needed.
* Original NET-4B's JS preload metadata lacks all three nglide files. Its data
  bundle is478,876,440 bytes.
* Corrected package and accepted NET-3A package are **identical in full**:
  480,371,584 bytes, SHA-256
  `0214046c6cc3cdbd8bc87efcae7aa3d95e8ef1a7591aad6538aec61e2c9073bf`.
* Added guest files are `drivers/nglide/voodoo2a.dll` (69,120 bytes),
  `glide3x.dll` (1,425,408 bytes), and `thrash.ini` (166 bytes). Existing resource
  changes are only the derived asset manifest and `nfs3.ini`'s native
  `ThrashDriver=webglide2` → `ThrashDriver=nglide`. These are the already accepted
  Glide3 layer's files, not edits to reference resources or a new graphics feature.

### Minimal change and prevention

The separate corrected build explicitly selects the existing accepted Glide3
resource layer. `cmake/Web.cmake` now rejects a `NFS_GLIDE3_GAME_PREVIEW` build
whose selected layer lacks any of those three nglide files. The Glide2 default
layer is unchanged and is not required to supply Glide3 files.

`tests/test_glide3_resource_guard.py` executes the actual CMake guard with isolated
path fixtures: complete Glide3 layer accepted, each missing module/config file
rejected, and Glide2 unaffected. These are configuration-guard tests, not fake DLL
startup tests. The full invalid NET-4B resource configuration is also rejected
by real project configuration before compilation. The valid profile compiles and
links without changing the translated game or backend.

No production source beyond this build/resource guard changes in NET-4B-FIX.
NET-4A/4B transport, automatic roles, relay, lobby, VM/FIFO, graphics, clocks and
synchronization are untouched. No reference resource, browser database, saved
file, previous preview or stable artifact is rewritten.

### Real Safari reproduction and acceptance

The old preview was launched in an owned Safari session using Start only. It
reproduces at`2026-11-11T22:52:51.646Z`:

```
[modules] Cannot bind path=drivers\nglide\voodoo2a.dll library=modern_glide3_thrash.dll error=3
```

The next records contain the original line127 assertion and WASM unreachable
trap, matching the supplied browser log. An earlier three-second observation
ended before guest startup and is not used as evidence of success or failure.

Corrected Safari execution, `net4b-startup-fix`:

* `22:54:14.816Z`: successful binding of the real nglide guest path to
  `modern_glide3_thrash.dll`.
* `22:54:14.817–818Z`: original DLL `PROCESS_ATTACH`, DllMain returns1, then
  execution enters real NFS at`4f7fa0`.
* Actual MAD intro runs. One normal Escape is sent only after verified intro
  progress; there is no subsequent game input, menu navigation or race.
* `22:54:20.635Z`: original `fedata/menus/main.mnu` opens and is read successfully.
  Three stable five-second menu windows each record320 presentation requests.
  No abort, missing contract or browser exception is reported.
* A single final screenshot was inspected and shows the original **Game Setup**
  menu, including One Player, Two Players, Connect Players, Load, Options and
  Exit Game. Thus this is an observed rendered menu, not a compilation/log-only
  claim. Presentation counts are not asserted to be unique visible frames.
* Temporary storage remains active, with no user IDBFS mount. No connection,
  lobby or three-machine race acceptance is inferred from this startup test.

Evidence remains ignored under `local/net4b-fix-review-v1/`, plus the owned
startup logs in `local/glide3-feasibility/game/` and the menu test's JSON/log/single
PNG in `local/glide3-feasibility/menu-query-comparison/net4b-startup-fix.*`.
Package comparison verifies actual bytes at the preload metadata's data offsets,
not merely source files or a copied DLL basename.

Pertinent regressions pass: nine NET-4B/resource-guard Python checks, three
launcher/log-download JavaScript suites, six freshly compiled CPU/WASM probes
(VM/FIFO, pause input, Glide3 threads, automatic roles, Winsock and native lobby
observer), relay capacity/Origin and automatic-role suites. NET-4B's previous
EA three-machine harness and GPU evidence remain applicable to unchanged
transport/admission/renderer sources; they are not misrepresented as new
three-Safari lobby validation.

### Replacement preview

Build **`nfs3-net4b-lobby-startup-fixed-preview-20261111T225223Z`**:

<http://127.0.0.1:8001/glide3-game-preview/nfs3-net4b-lobby-startup-fixed-preview-20261111T225223Z/nfs3hp.html>

Use this same URL in three Safari instances, without `netRole`. The existing
loopback8004 three-endpoint relay and previous lobby-only instructions apply.
The profile remains temporary MEMFS. First check Start reaches the original
menu, then perform the three-player lobby/leave/rejoin test above and return
three labeled logs. **Do not start a three-player race.**

The104 protected historical artifacts, the failed NET-4B preview itself, stable
builds and the eight unrelated files are preserved. No cleanup, commit or push.
