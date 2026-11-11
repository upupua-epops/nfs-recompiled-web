# NET-2A: passive original EA lobby coherence audit

## Scope and current evidence

Baseline: `port-web`, checkpoint
`bc0ec6e56afc4756eaa4cdd797607aed69c79cab`.
NET-1's real two-Safari test established TCP, matching 449/98-byte consumed
streams, original EA version/join success and user-confirmed lobby access.
It recorded two machines at both endpoints. It did not identify all displayed
participants or prove agreement of options. Those results are preserved in
`net1-websocket-lobby.md`; they are not a substitute for this audit.

This increment instruments the original lobby without replacing messages,
callbacks, state assignments or UI. No adapter defect is demonstrated yet and
no transport/scheduling correction is proposed on the present evidence.
The user completed the two-Safari test of 133349Z: the lobby displayed and updated
correctly, and participants/options appeared coherent. No screenshots were taken;
this is manual visual validation without retained graphical evidence. The logs
also support the specific record/option/membership findings below. An attempt to
start a race subsequently froze the lobby; race execution is not validated. See
[NET-2B transition diagnosis](net2b-race-transition.md).

## Native contracts established from the pinned executable

Executable SHA-256:
`240a083a78ac3b836f0bdf3fe643a1c6568c12eefa5a186a2f6edd808596dca6`.
The inspected read-only translation is
`build/modern-glide3-game-generation-1080-v1/nfs3hp.{25,26,27}.cpp`.
The original binary and translation are not overwritten. No Android code or
alternative networking protocol was introduced.

| Record / consumer | Established layout and behavior | Comparison limits |
|---|---|---|
| Kind 1, `sub_4a66c0` → `sub_4a68d0` | 124-byte session record at `0x7a2214`; original handler copies it and publishes `0x7a2296`. | Includes fields specific to the recipient. Arrival alone is not UI synchronization. |
| Machine names | Eight bounded 11-byte fields starting at session offset 1. `4a6716..4a672f` copies the local name from `0x6fd2fc`; `4a6793..4a67c1` builds peer names. | A machine is not necessarily identical to a player slot. Empty/stale bytes must not be counted as live participants. |
| Count / local index | Machine count is a **16-bit word** at `0x7a2276` (session +98); local machine is the word at `0x7a2278` (+100). | Reading the dword at `0x7a2274` and shifting 16 reaches the count; its low word is not another participant count. |
| Slot mapping | Eight signed words at `0x7a227a` (+102); `sub_4a6690` searches them to resolve a machine to a slot. `-1` is used by the UI's empty branch. | Machine index, slot index and diagnostic `localPlayer` are distinct. Do not infer identity from socket or GL handles. |
| Kind 2, `sub_49aa80` → `sub_49b2b0` | 40-byte session-option record at `0x79f8f0`; receiver copies 40 bytes and publishes `0x7a2298`. `sub_49a520` consumes the update on the client. | Not all bytes have identified semantics; native graphics preferences are not automatically common lobby options. |
| Kind 3, `sub_49a8e0` → `sub_49b310` | 96-byte player record: type +0, slot dword +4, name +9 (11-byte bounded field), native car ordinal +20. Stored at `0x79f5f0 + slot*96`; receiver publishes `0x7a229a`. | Self-owned updates may legitimately be ignored by the native handler. Hash differences may include padding or unidentified fields. |
| Local player changes | `sub_49a520`, `49a589..49a643`, compares local native configuration/name with cached player data and calls `sub_49a8e0` when needed. | No observer writes the cache or publishes an update on its behalf. |
| Join / departure | `sub_49eae0` maintains native connections, invokes `sub_4a66c0` when membership changes; `sub_49ecf0` handles native removal/disconnection. | Real departure, name changes and rejoin must still be exercised manually; a transport FIN test is not lobby validation. |
| Lobby rendering | `sub_49ae30`: mapping `-1` selects the empty path at `49af9e`; a mismatched record slot selects the pending path at `49afd5`; `49b0e0..49b0e5` passes `record+9` to `sub_452120`. | Logged text is submitted to the native draw routine, not read back from pixels. Screenshots distinguish submission from the final UI. |

### Session-option fields

The following byte transfers are directly established by `sub_49aa80`
(`49aa8e..49ab1b`) and its consumer `sub_49a520` (`49a800..49a8bc`):

| Wire offset in the 40-byte record | Native configuration address | Semantic confidence |
|---:|---|---|
| 1 | `0x6fd3b8` | Native session mode field; individual enum meanings are not certified here. |
| 2 | `0x6fd4ac` | Track index, also identified by the existing native fog/track diagnostic in `src/nfs3hp/web_video_modes.cpp`. |
| 3 | `0x6fd504` | Transfer established; UI meaning not assigned. |
| 4 | `0x6fd4b4` | Transfer established; UI meaning not assigned. |
| 5 | `0x6fd4b0` | Transfer established; UI meaning not assigned. |
| 6 | `0x6fd4d4` | Transfer established; values ≥4 have an additional name-to-index mapping through `sub_439990`. Do not require raw ordinal equality for that path. |
| 24, 25, 26 | `0x6fd4d0`, `0x6fd4e8`, `0x6fd4c4` | Transfers established; UI meanings not assigned. |
| 27 | `0x6fd4cc` | Weather, independently identified by the existing native diagnostic. |
| 28 | `0x6fd4c8` | Night setting, independently identified by the existing native diagnostic. |
| 29 | `0x6fd4c0` | Transfer established; UI meaning not assigned. |
| 32 (four bytes) | `0x6fd3b4` | Transfer width established; units/meaning not assigned. |
| 36 | `0x6fd470` | Transfer established; UI meaning not assigned. |

Offsets 8–23 contain an additional car-name block in the conditional path of
`49ab20..49ab3b`; the audit retains it raw without guessing its active semantics.
The record's raw bytes, numeric fields and native configuration values are all
retained so a manual option change can be traced across send, receive, native
copy and consumption. A difference before the consumer runs is not itself an
adapter defect. Track/name resolution or per-player local choices must be
considered before describing a persistent mismatch as faulty synchronization.

## Passive instrumentation

`scripts/prepare-net1-address-profile.py --lobby-trace` adds verified read-only
boundaries to a **new derived profile**. It retains the validated two ABI repairs
and NET-1 join admission. Every original instruction remains; a regression strips
only observation calls and recovers the source exactly. Opcode/PC anchors are
checked before insertion. Generated C++ is never edited by hand.

Observation sites cover:

- Native `sub_4a60e0` entry for actual kind-1/2/3 send records, preserving their
  exact lengths and recipient argument. Other kinds are outside this audit.
- Kind-1/2/3 handler entry and post-copy boundaries; host membership rebuild,
  removal, local player broadcast and the client configuration consumer.
- The lobby's actual empty/pending/name drawing branches, with slot index and
  the bounded name passed to the original text routine.
- The end of native lobby drawing, at most once a second, to observe unchanged
  callbacks/updates that happened between event boundaries.

`experiments/net1/lobby_audit.h` decodes fixed-width copied records; unknown bytes
remain visible as raw hex. `guest.cpp::lobbyCheckpoint` reads only while the
existing VM is already held. It never acquires/releases that VM, alters CPU
registers or borrows guest memory across waits. Full states and UI rows coalesce
when unchanged; repeated identical messages retain exact atomic counters.
The shared-session comparison hash excludes **only** bytes 100–101, because
`4a6896` writes the recipient's own machine index there. Original bytes remain
unchanged in the diagnostic. Hashes alone do not establish all field semantics.

Output is bounded: first 128 changed events on stdout, then a live ring of the
most recent 32 events plus the latest coherent native state. There are no
per-triangle or graphical changes. `nfs_net2a_lobby_snapshot` reads this host copy
using try-lock only; a busy publisher returns an explicit diagnostic instead of
waiting for guest execution. The existing five-second diagnostic collector caches
this bounded history in JavaScript without repeatedly printing it. Download log
adds that copy as `[net2a-lobby-final]`, with `fresh=false` and its JS cache age;
the click itself performs **no WASM/VM call**. Busy/error collection retains the
previous copy. A missing summary does not discard the already collected log.
The launcher fixture explicitly makes the export throw after collection and
verifies that a download click does not invoke it. Snapshot timestamps describe capture/change,
not proof of identical cross-tab clocks or continuous observation between sites.
`publicationDrops` and `invalidObservations` must be checked before drawing
conclusions from an absent event.

The audit is disabled when the derived profile is generated without
`--lobby-trace`. It changes neither native options nor networking decisions.

## Technical reproduction and preservation

Evidence directory: ignored `local/net2a-review-v1/`.

- Ten pinned-profile tests pass, including exact recovery of instructions after
  removing lobby observations and rejection of changed opcode anchors.
- Native C++ decoder and Node/WASM observer tests pass. Controlled fixtures
  exercise eight slots, two named machines, recipient-specific indices, changed
  options, invalid ranges, JSON escaping and bounded names. Observer calls leave
  the entire mapped guest image and CPU unchanged, retain VM ownership, coalesce
  unchanged snapshots/rows, count repeated messages exactly, cap history at 32
  and return immediately under an explicitly held publication lock.
- The emitted 128-event fixture log parses as JSON and matches the controlled
  machine names/count/mapping and car ordinal. These are **not real EA peers**.
- Existing Node/WASM NET-1 guest, address and connect regressions pass, including
  original EA state callback and coordinated native join admission. There is no
  transport, relay, FIFO, timing or physics implementation change.
- Temporary/persistent launcher, persistence and log-download Node fixtures pass.
  The relay test passes with real local WebSockets on an ephemeral test port;
  its first sandboxed invocation was denied network access and was rerun with
  authorized local access. The running relay on 8002 is not restarted.
- Release compilation and linking pass. Existing preload-size and pthread/memory
  growth warnings remain; they are not hidden or called successful gameplay.
- All 39 manifest-listed artifacts across the existing eight protected principal,
  Glide2/3 and NET-1 previews match. The new staged preview has 316 matching source
  hashes and its own artifact hashes. The eight unrelated untracked files match
  their preserved fingerprints. No cleanup, dependency installation, commit or
  push was performed.
- HTTP200 responses for principal, validated NET-1, the final NET-2A HTML and its
  manifest match their on-disk bytes. This checks serving, not game execution or
  two-peer coherence. Evidence: `integrity-final.json` and `http-final.json`.

Changed files: `experiments/net1/{guest.cpp,guest.h,lobby_audit.h}` for the passive
observer/publication; `scripts/prepare-net1-address-profile.py` for opt-in pinned
boundaries; the preview HTML for periodic JS cache/export; `CMakeLists.txt` for
the isolated WASM test; `tests/{net2a_lobby.cpp,test_net1_profile.py,
glide3_temporary_launcher.cjs}` for observation and download regressions; this
report and the NET-1 follow-up link. No shared `src/`, `include/`, `disasm/` or
`web/` file changed. The existing `joinAdmission`, blocking-wait and import-install
function bodies match the published checkpoint exactly.

The fresh build uses the existing ignored NET-1 build workspace, reconfigured
with a new derived profile and build ID. Previously **staged** previews are
immutable and were not regenerated. To reproduce into new paths, use the existing
NET-1 CMake recipe with `--lobby-trace` in addition to
`--trace --join-trace --socket-abi --receive-trace --join-admission`, select that
new profile via `NFS_NET1_ADDRESS_PROFILE_DIR`, set
`NFS_WEB_FLAVOR=net2a-lobby-preview`, and keep persistent storage OFF. Run
`web_net2a_lobby_test` through `scripts/run-web-probe.cjs`; requiring its JS
without calling main is not a test.

## Isolated preview and one manual test

Historical instructions below are retained for reproduction, not a request to
repeat NET-2A. The supplied host/client logs establish two machines with local
indices 0/1 and mapping `[0,1,-1,-1,-1,-1,-1,-1]`; both active 96-byte player
records (HOST and CLIENT), all 40 session-option bytes and the 14 observed native
configuration values agree at the final captured states. Track changes 0→1→0
propagate. Two departures and subsequent rejoins are recorded on the host, with
the UI switching the second slot between empty/pending/CLIENT. No CLIENT2 name
appears, so a rename to that different value is not certified. Internal machine
label `P 1` and displayed player name CLIENT are different record types; their
difference is not itself a UI or transport error. This evidence does not certify
every option, readiness/start synchronization or multiplayer racing.

Build: **nfs3-net2a-lobby-preview-20261104T133349Z**.
Private per-document temporary MEMFS; no IndexedDB mounts, migrations or saves.

- Host: <http://127.0.0.1:8001/glide3-game-preview/nfs3-net2a-lobby-preview-20261104T133349Z/nfs3hp.html?netRole=host>
- Client: <http://127.0.0.1:8001/glide3-game-preview/nfs3-net2a-lobby-preview-20261104T133349Z/nfs3hp.html?netRole=client>

Close only previous NET-1 test tabs to free the relay's two roles. Using the
game's existing name editor, choose distinct short names (for example HOST and
CLIENT), then perform the already validated native TCP Host/Join flow with
10.0.0.1. **Do not start a race.**

1. In the shared lobby, check names/count on both screens. Take one screenshot
   of each endpoint; do not infer agreement from the host alone.
2. On the host, change one session option the original UI permits (preferably
   the circuit), confirm normally and observe whether the client agrees. Do not
   change graphics quality or choose Start/Race. Note the old/new visible option.
3. Let the client leave through the normal game UI while the host stays. Check
   that the participant disappears; a host screenshot at this point records the
   display result. If supported by that native flow, rename the client CLIENT2
   and rejoin without reloading. Stop and report the exact screen if blocked;
   do not force native states or restart repeatedly to hide a failure.
4. Download the logs in both tabs after the final lobby state. Return both logs,
   the screenshots and the visible option change/result. No console, diagnostic
   markers, timed drive or race is required.

Acceptance is field-by-field agreement of the observed records and displayed
names/count, correct propagation of that one confirmed option and a consistent
departure/rejoin. It does not certify every option, simultaneous changes,
readiness, track loading or multiplayer racing. Any disagreement must first be
located at send → receive → native state → native text submission → screen;
only a demonstrated adapter defect justifies a separate minimal correction.
