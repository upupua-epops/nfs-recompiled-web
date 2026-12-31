# NET-3 — Automatic transport roles from native Create/Join

## Published base and scope

Phase A is committed and pushed to `origin/port-web` at
**`81e1041d9194000777b7aa20cea8595f0f0e0c35`**. Local and remote SHA were checked
equal. Origin is `https://github.com/upupua-epops/nfs-recompiled-web.git`.
The25-file checkpoint includes only GFX-DEFAULTS-1, NET-2R/S and associated
tests/documentation; [its exact inventory](gfx-net2rs-integration.md) excludes
the eight unrelated headless/space-review files and all generated artifacts.

The user accepts first-run defaults in Safari and removal of the tested
Summary33 retention. In the latter test, HOST returned to the multiplayer lobby
but CLIENT reached the initial game screen, leaving HOST alone. This is **not**
acceptance of symmetric exit or session preservation. That asymmetry remains
uninvestigated and unchanged here.

NET-3 is the subsequent automatic-role increment, integrated together with
NET-3A after the Safari acceptance recorded below. Its only behavior
change is selection/release of the virtual TCP endpoint's transport role from
original native actions, rather than requiring a URL role. It does not write
EA role/session state, manufacture packets/ACKs, change any admission rule,
alter native timing/physics or add players/rooms.

## Audit: why initial registration cannot choose HOST

Previously `experiments/net1/guest.cpp::openCallback` used
`netRole=host ? HOST : CLIENT`, so a URL without a parameter silently selected
CLIENT. It sent the role in HELLO before `WSAStartup` could return. The relay
then assigned10.0.0.1/10.0.0.2 according to that explicit role.

Original `sub_4f5ba0` calls WSAStartup at `4f5bb0` to query provider availability;
the TCP provider also calls it at `4f63fa` in `sub_4f63d0`. These uses can precede
a Create/Join decision. Winsock initialization is therefore not evidence of
which menu action the player selected. Both native endpoints can also own
listeners, so `listen` alone does not identify a game HOST. Opening order,
socket handles and first listener are not used as role heuristics.

The native Modern executable remains pinned to SHA-256
`240a083a78ac3b836f0bdf3fe643a1c6568c12eefa5a186a2f6edd808596dca6`.
`tests/test_net3_profile.py` compares original instruction bytes in seven
relevant menu/provider/session functions directly against that PE. Existing
NET and GFX source audits are reused.

| Original path | Evidence and chosen boundary |
| --- | --- |
| Create | Original callback `sub_43f7e0` dispatches the TCP branch with EDX2 at `43f875`, then calls `sub_49e5f0` at `43f87f`. The helper saves this provider argument at `[EBP-8]` (`49e5fc`), closes any previous provider through `49e6e3 → 4f4e60`, then constructs the new provider through `49e743 → 4f4d10`. **`49e6e8`**, after old-provider cleanup and before opening the new provider, selects HOST only when that saved argument is2. Hooking earlier would risk losing intent during the original WSACleanup. |
| Join/search | `43f247 → 49e3d0` can initialize the provider and enumerate sessions before the player confirms an address. It makes no automatic game-role claim. Canceling this dialog before connection therefore does not newly reserve CLIENT. |
| Join/confirmed address | `sub_43f680` validates the address through `43f6e2 → 49ea70`, then calls `49e800` at `43f70c`. **Entry `49e800`** selects CLIENT only when the native provider `[55e71c]` is2, before `49e871 → 4f4ed0` initiates connection. Original cancellation, handshake and error paths remain intact. |
| Leave/failure cleanup | `sub_49eed0` closes native connections and listener/session services on its existing paths. **`49ef95`**, before its original active-session flag clearing, releases the automatic role. The original non-session branch jumps directly to `49ef9d`, bypassing this hook. The generic epilogue is deliberately not treated as proof of cleanup. |

English resources contain Create Game(text1459), Join Game(1461), and older
Host Game/Join Game labels21/23. No menu resource, callback result, guest role
word `[7a22da]`, UI action or screen is replaced. The engine continues to choose
its own native role and execute its own connection/cleanup logic.

## Minimal transport contract

1. With no query parameter, the new profile sends **HELLO0**. The relay registers
   an endpoint and returns real Ready with a unique neutral address10.0.0.3 or
   10.0.0.4. These addresses identify endpoints, **not** player roles. Initial
   Winsock still waits for real relay readiness; no fabricated startup success
   is introduced.
2. At the audited native action, the adapter requests HOST1 or CLIENT2 using
   transport-control `Role`/`RoleReady` envelopes14/15 and a request serial.
   These are relay envelope operations, not EA message types or barrier IDs.
   The role is confirmed only by the matching relay response. There is no EA
   state write or synthetic EA callback.
3. The relay maintains one HOST and one CLIENT maximum. A duplicate claim fails
   with10048. A role change/release with live virtual streams fails with10056;
   it never redirects a live stream or changes its identity. Endpoint IP and
   existing listener keys stay stable across a safe role change.
4. The existing virtual HOST address10.0.0.1 resolves to the registered HOST's
   endpoint for connection routing. This transport alias works for automatic
   and explicit clients; original accepted-peer endpoints and source ports are
   retained. Legacy explicit HOST/CLIENT registration keeps its original IPs.
5. Native cleanup requests role0. Final WSACleanup also closes the WebSocket,
   clears local selection state and removes relay registration through the
   existing disconnect path. Ordinary native socket closes remain authoritative
   for resource lifetime. No socket or EA session is forcibly closed just to
   satisfy a role change.

The controller distinguishes desired/confirmed roles, pending request and error.
There is at most one in-flight role request. Stale/mismatched replies are
rejected; failed claims preserve the prior confirmed role. The existing bounded
network wait pattern releases/reacquires the VM, including graphics retirement
and FIFO. A new role wait requires actual VM ownership and recursive depth1;
unsupported recursive invocation fails explicitly, without partially unlocking.
No guest reference crosses the wait and CPU/register/stack state is unchanged.
The10-second host-monotonic transport deadline is independent of the guest EA
clock. On expiry, failure is recorded while the unresolved request remains
pending; a second request cannot overlap it. No native deadline is accelerated.

Errors feed existing Winsock failure paths for startup/socket/listen/connect;
the original game decides what UI/error transition follows. No success return
is forced to continue. Full end-to-end UI treatment of duplicate/absent HOST
still requires Safari testing.

`?netRole=host` and `?netRole=client` keep legacy explicit registration and bypass
native role mutations. They select transport identity, not an original menu
action. A contradictory native action is not silently rewritten. Unknown or
empty explicit role values are rejected; absence of the parameter means auto.

## Isolation, generation and files

`NFS_NET3_AUTOMATIC_ROLE` defaults OFF and requires NET-1 plus the separately
verified NET-3 overlay. Original NET-1/NET-2 previews retain their old binaries
and URLs. NET-3 runs a separate loopback relay at **8003**, leaving the existing
relay8002 untouched. Both use the same backward-compatible byte-relay code;
no public relay, third player, EA parser or simulation server is introduced.

The overlay generator derives new files from the combined GFX+NET-2R/S profile.
Only parts25/26 gain the three exact native checkpoints. Removing those hooks
recovers the input translations byte-for-byte; all other overlay files and all
original barrier scopes remain identical. No C++ generation reference or local
PE/resource is edited in place.

NET-3 modified files:

* `CMakeLists.txt`: explicit experimental flag/profile verification and role test.
* `cmake/Web.cmake`: isolated launcher notice and optional override links.
* `experiments/net1/guest.cpp`, `guest.h`: native checkpoint, bounded role wait,
  control-response/error handling and diagnostics; legacy path remains compiled
  when NET-3 is OFF.
* `experiments/net1/stream.h`: transport envelope enum/decoder extension only.
* `experiments/net1/relay.cjs`: neutral registration, guarded role ownership and
  virtual HOST alias; opaque stream data/credit/FIN behavior is preserved.
* `scripts/run-net2h-paired.cjs`: optional neutral-registration/role setup for
  native barrier tests; default historical harness behavior is retained.
* `scripts/stage-glide3-game-preview.py`: accurate NET-3 relay/profile manifest.

New files: `experiments/net1/role_selection.h`,
`scripts/prepare-net3-role-profile.py`, `tests/net3_role_guest.cpp`,
`tests/net3_role_state.cpp`, `tests/net3_role_query.cjs`,
`tests/net3_role_relay.cjs`, `tests/test_net3_profile.py` and this report.

## Verification and coverage limits

Ignored evidence: `local/net3-role-review-v1/`. No user database is opened.

| Check | Result / limits |
| --- | --- |
| Native/profile checks |69 Python tests pass:44 NET-2H–S/defaults/NET-3 checks plus25 NET-1/video-selection/Fog-resource/log checks. They include original PE bytes, reversible NET-3 hooks, unchanged admission header and saved/default configuration branches. |
| Role state and actual query parser |Node/WASM state unit and Node execution of the actual browser query expression pass neutral/host/client/release/retry, invalid selection, serial/stale reply and disconnect cases. |
| Real guest role adapter |Node/WASM executes the production checkpoints with controlled transport responses. HOST/CLIENT/release/retry, duplicate error, wrong PC/provider, recursion rejection, exact CPU preservation and actual FIFO VM release/readmission pass. This is not native menu replay. |
| Real relay |Two neutral connections can choose roles opposite to opening order. Missing/duplicate HOST, active-stream role-change rejection, exact opaque bytes, cleanup/retry/swap and both mixed override combinations pass. Legacy NET-1 relay regression passes. |
| Legacy native regression paths |Fresh separate builds run320 H/I/J/K/L/M/R/S pairs,1,680 original barrier completions and callbacks. Actual protocol bytes, ACKs, native returns, cancellation, memory/ownership guards and inverse Finish7 remain checked. |
| Neutral-address EA barrier integration |An additional40 startup pairs plus40 Summary33 pairs execute original EA barriers/callbacks over neutral registration and explicit **test-controller** role assignment. This validates600 completions/callbacks over the new relay routing, not a native Create/Join UI or lobby-handshake replay. |
| Shared CPU/launcher/storage regressions |16 fresh Node/WASM probes pass NET-1 ABI/address/connect, lobby/transition, VM/FIFO, pause input, threads/TLS/graphics ownership, ranges, memory protection, config, video/Fog/textures/Modern APIs and defaults. Seven JS suites pass persistence/launchers/Fog retirement/download/default byte roundtrip with isolated doubles. |
| Build |Fresh full Modern compilation/link passes. Initial type-deduction error in the new role adapter was corrected to the existing explicit Mutex pointer conversion. Staging was rerun after enabling the required compile-command export; no failed/partial preview is published. |
| GPU |Existing Safari contracts, THRASH draw/fixture/pattern and mode probes pass, including formats, alpha/depth, Fog, lines, LFB/finish and1080 transitions. All29 historical THRASH RGBA sample records match NET-2S exactly. Renderer sources are unchanged. This is not full race-frame/Windows parity. |
| Safari startup only |Two separate documents open the same parameter-free preview URL and reach Running after Start, temporary MEMFS, introductory canvas640x480, no recorded fatal errors in the20-second observations per document. No native menu input or race is automated. These observations do not reach the multiplayer provider/role decision and do not validate the configured race resolution. No screenshots are taken; the test session is then closed. |

At implementation time, the original lobby/race and reuse UI paths remained
pending: the automated barrier harness could not establish those transitions.
The subsequent user-operated Safari acceptance below validates automatic roles,
Create/Join, race entry, early exit from either role, lobby return and repeated
iterations in the tested configuration. No multiplayer race was initiated
automatically. The earlier NET-2S Hot Pursuit/results asymmetry is a distinct
flow and is not retrospectively reclassified by this early-Quit test.

## Preview and one manual session

Build: **`nfs3-net3-automatic-role-preview-20261111T155506Z`**.

Open the **same URL in both Safari instances**:

<http://127.0.0.1:8001/glide3-game-preview/nfs3-net3-automatic-role-preview-20261111T155506Z/nfs3hp.html>

Diagnostic overrides, optional:

* [HOST](http://127.0.0.1:8001/glide3-game-preview/nfs3-net3-automatic-role-preview-20261111T155506Z/nfs3hp.html?netRole=host)
* [CLIENT](http://127.0.0.1:8001/glide3-game-preview/nfs3-net3-automatic-role-preview-20261111T155506Z/nfs3hp.html?netRole=client)

All are private **temporary MEMFS**, no IndexedDB restore/write. First-run
defaults come from GFX-DEFAULTS-1; valid native records retain their bypass.
The five Fog levels, native timing, FIFO and existing barrier rules are intact.

Original manual test procedure (retained for reproducibility):

1. Open the normal URL on both pages and press Start. On the first, try Join
   before a HOST exists, then cancel/back out through the original UI.
2. On the second choose the original Create Game action with TCP/IP. On the
   first choose Join Game and use10.0.0.1. Check both original lobby participants.
   This deliberately lets the first opener become CLIENT.
3. Start a race manually. Check both enter the original race; optionally exercise
   the already supported Escape/Continue cycle. No complete race is required.
4. Leave through original menus. If both pages are available for another session,
   reverse Create/Join choices without editing URLs. A failure or asymmetric
   exit is evidence to report, not permission to force session preservation.
5. Download the complete log from each page after the attempted flow, or while
   blocked. Identify them as page A/B and say which chose Create; the logs retain
   requested/confirmed roles, errors and original EA/VM/barrier observations.

No markers, console commands or automatic native menu inputs are needed.
Override-only and duplicate-HOST interactive cases may be validated separately;
the current tests establish their transport contracts, not their rendered UI.

The original NET-3 implementation-time integrity check preserved94 artifact fingerprints: the79 protected
artifacts plus GFX-DEFAULTS-1, NET-2R and NET-2S preview files. All eight unrelated
files retain their hashes. The original server8001 and relay8002 keep their
existing processes; only the new relay8003 was added. That initial NET-3 diff
had eight modified and eight new files; NET-3A adds the separately documented
Quit32 policy, reproducible adapters and tests. The joint checkpoint excludes
the eight unrelated untracked files and all generated artifacts.


## Subsequent Safari evidence — NET-3A input session

The user tested `nfs3-net3-automatic-role-preview-20261111T155506Z` in two
Safari instances using the same URL without `netRole`. Native Create assigns
HOST and Join assigns CLIENT; both connect, enter the original lobby and reach
a multiplayer race. The supplied complete logs independently record confirmed
roles1/2 with override0 and established streams. This validates those role and
race-entry paths for this session; it does not validate every cancellation,
reconnection or role-swap UI path.

The early `Esc → Quit → Yes` attempt then stalls: HOST waits32 and CLIENT waits7.
This is a separate native VM-admission dependency, investigated and reproduced
in [NET-3A](net3a-early-quit-barrier32.md). It is not evidence that automatic
role selection failed. Earlier statements about pending manual role acceptance
refer to the original implementation-time tests.


## Joint NET-3 / NET-3A Safari acceptance and checkpoint

The user explicitly confirms successful manual testing in two real Safari
instances: both open the same URL without `netRole`; Create selects HOST and
Join selects CLIENT; creation, joining and native race entry work. Early
`Esc → Quit → Yes` was exercised from **both HOST and CLIENT**, with return to
the lobby and several further iterations without blocking. The user also
reports completed original barriers/native returns, without timeouts or
admission-diagnostic drops.

The accepted implementation is the NET-3A preview
`nfs3-net3a-early-quit-preview-20261111T163058Z`, which includes automatic roles.
These final manual results are the user's acceptance statement in the closing
request. No additional final-session log files were attached to that request;
no new packet counts, timestamps, iteration count or unobserved ACK path is
invented. The complete earlier failure logs and automated proofs remain
separately identified in the NET-3A report.

This closes the tested automatic-role and early-Quit lifecycle. It does not
validate all tracks, modes, browsers, duplicate/missing-HOST error dialogs,
role swaps, disconnections/recovery, persistent multiplayer sessions or public
network play. The original explicit diagnostic overrides remain covered by
transport tests, not an exhaustive interactive matrix. No physics, renderer,
FIFO, timing, fog, saves or persistence behavior is changed by the checkpoint.

The integration audit covers only NET-3/NET-3A source, tests and these reports.
It rechecks99 protected artifact hashes, including the original79 and later
previews, and all8 foreign-file hashes; the new NET-3A preview is also checked
against its own manifest. No user database is opened. Final verification and
publication use a normal fast-forward push to `origin/port-web`; previews,
logs, saves, local evidence and the unrelated headless/space files are excluded.


## Joint checkpoint inventory and final checks

Final verification re-ran76 Python checks,17 Node/WASM CPU probes,8 JavaScript
suites,2 isolated relay suites, the native role-state unit and40 paired
Quit32/Finish7 runs (20 retained,20 ordinary sequences). All passed. The existing
experimental build is up to date (`ninja: no work to do`); no preview is rebuilt
or replaced. The320 historical pairs and29 matching THRASH RGBA sample records
are reused after verifying that their compiled production inputs remain
byte-identical. These synthetic GPU results do not claim full Windows parity.

The exact joint commit inventory is:

```text
CMakeLists.txt
cmake/Web.cmake
docs/net3-automatic-role-selection.md
docs/net3a-early-quit-barrier32.md
experiments/net1/barrier_admission.h
experiments/net1/guest.cpp
experiments/net1/guest.h
experiments/net1/relay.cjs
experiments/net1/role_selection.h
experiments/net1/stream.h
experiments/net2h/CMakeLists.txt
scripts/prepare-net3-role-profile.py
scripts/prepare-net3a-early-quit-fixture.py
scripts/prepare-net3a-early-quit-profile.py
scripts/run-net2h-paired.cjs
scripts/stage-glide3-game-preview.py
tests/net2h_paired.cpp
tests/net3_role_guest.cpp
tests/net3_role_query.cjs
tests/net3_role_relay.cjs
tests/net3_role_state.cpp
tests/test_net2r_profile.py
tests/test_net3_profile.py
tests/test_net3a_profile.py
```

The eight foreign headless/space-review files stay untracked and unchanged;
they are not part of this inventory. Existing ignored `build/`, `local/`, logs,
previews and saves stay outside the commit. No functional code changes are
introduced during closure; only the two reports are updated for acceptance.
The commit SHA, push outcome and final local/remote equality are reported from
Git after publication rather than embedding a self-referential commit SHA here.
