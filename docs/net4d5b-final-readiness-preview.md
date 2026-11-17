# NET-4D5B-C — Final regression gate and experimental MEMFS preview

## Decision and exact URL

**The current regression gates pass; one experimental game preview is staged.**
The historical Ready intermittence is explicitly **not fixed or explained**.
Publication relies on the user's NET-4D5B-C exception, not on reclassifying the
old failures. No Loading completion or N-machine racing acceptance is claimed.

Build: `nfs3-net4d5b-loading-preview-20261114T000112Z`.

<http://127.0.0.1:8001/glide3-game-preview/nfs3-net4d5b-loading-preview-20261114T000112Z/nfs3hp.html>

This is the previously compiled, never previously staged NET-4D5B candidate,
now published into its own new directory after validation. The compiled ID is
retained accurately; it is not relabeled as a later compilation. No earlier
preview, stable build or main URL is replaced. The independent synthetic GPU
regression page is a test artifact, not a second playable game preview.

## Regression matrix and evidence scope

| Gate | Result | Evidence / boundary |
| --- | --- | --- |
| Ten-callsite N-VM policy |72/72 retained; revalidated by profile tests|N2/3/4/8, six native components, three arrival orders,864 native returns,690 original peer ACKs; not contiguous Loading|
| Network/readiness baseline |33/33 retained from NET-4D5B-R|Independent original binaries, N2/3/4/8 A/B/C and NET-2/NET-3 cases; includes intentional negative-policy stalls|
| Dedicated Ready bootstrap |56/56 retained from NET-4D5B-R|16+40 three-process trials; does not explain old intermittence|
| CPU/WASM |13/13 current|VM/FIFO, pause/input, Glide3 threads, guest transport, auto roles, native lobby, textures, fog, video, configuration, memory protection/range validation, Modern API|
| Transport/launcher/storage/download |11/11 current|NET1 relay, role parsing/relay, NET4A transport, N-endpoint relay profile, temporary/persistent launchers, download, graphics launcher, fog retirement, defaults/storage; isolated synthetic storage|
| Grouped profile |4/4 current|Exact overlay reversibility, manifest authentication, explicit opt-in,72 native-case assertions and N2 delegation|
| GPU in real Safari |7/7 current|contracts, driver, fixture, pattern, video-modes, serialized-state, draw-sampling-contract|
| Native preload resources |3/3 current|Byte equality against read-only local reference DLL/wrapper/INI, extracted from actual packaged offsets|
| Served artifacts |5/5 current|Full streamed HTTP size/SHA-256 equality, not just successful requests|
| Single-browser startup |pass, qualified below|Start only, real translated DLL and game entry, actual SDL/WebGL2 provider and MAD presentation; no multiplayer|
| Source/artifact preservation |pass|All911 pre-existing nonignored source files,114 protected artifacts, prior D3/D4B previews and8 foreign files unchanged|

The retained network matrix is the **latest33/33** in
`local/net4d5br-review-v1/traced-network-v2/native-regressions.json`, not the older
31/33 matrix. The two old failed cases and their diagnostic records remain
unchanged. No newly executed regression or startup here reports a Ready failure.
The untouched two-player policy has both native harness delegation assertions
and the prior independent two-player network controls; a new Safari two-player
race is not claimed.

The current GPU harness links `build/web-net4d5b-v1/libnfs_core.a`, preserving the
production Draw/Dispatch timing policies. It traverses the actual translated
THRASH DLL in its driver/pattern cases. Results include normal mode initialization,
RGB565/ARGB1555/ARGB4444, alpha/depth/occlusion, lines, Q fog and pass exclusion,
LFB/finish/presentation, texture replacement,640→720→1080→720→640 transitions,
serialized-state behavior and exact RGBA/counter equivalence in the Draw sampling
contract (including transparency, fog and mirror cases). Synthetic pixels do not
validate the appearance of an N-machine race or Windows visual parity.

The first GPU configure invocation omitted the already-approved Python path and
failed before tests during pinned video-fixture generation. Supplying
`GLIDE3_PYTHON=local/modern-tools-py313/bin/python` fixed that test-build setup;
no tools were installed and no code was changed. Both configuration logs remain
in the ignored review directory. All seven actual GPU modes subsequently exit0.

## Real startup and resource coherence

The served preload contains the original native bytes:

| Path | Bytes | SHA-256 |
| --- | ---: | --- |
| `drivers/nglide/voodoo2a.dll` |69120|`f15f4f574ddd94b057c7b6e43c17c290d12baf9f362d34004c488487033c689b`|
| `drivers/nglide/glide3x.dll` |1425408|`87842a85d1bfda4217e691a9d4412915c74905eed818c5a727e2f2d6b814edb6`|
| `drivers/nglide/thrash.ini` |166|`e2c4e128a3c9dd7fb6cddf10a83e29613f70c392e8b938eac0577a66ff98022c`|

Packaging the historical wrapper does not execute or translate nGlide. The
existing registered Glide3 contract backend services the translated THRASH DLL.
The actual Safari startup log establishes:

* 00:57:45.585 UTC: `[modules] Bound verified staged path=drivers\nglide\voodoo2a.dll
 to translated library=modern_glide3_thrash.dll`.
* 00:57:45.587: `DllMain returned1; entering real NFS entry 0x4f7fa0`.
* Actual SDL shared WebGL2 context is verified; browser context attributes include
 `alpha:false`. The initial movie changes to its native640×480 target; this is
 not a race-resolution acceptance test.
* The original `titleav.mad` is read/decoded, nonzero frame samples are observed
 and `startup-mad-progress.framesPresented` advances. This is genuine startup
 presentation evidence, not a fabricated success return.

One owned Safari instance was opened, Start was pressed once, and status was
observed for66.26 seconds. No keyboard event, menu navigation, Create/Join,
multiplayer session or race was performed. The initial observer incorrectly
read `.value` from the log's `<pre>` and therefore got null. **Within the same
running session**, the correct existing `window.previewLog`, `previewBootstrap`
and `previewMilestones` getters yielded399 bounded retained lines, including
binding, context verification and movie progress. That evidence is saved in
`startup-observed.{json,log}`. The initial null observation is retained separately,
not presented as a complete65-second error audit. Menu appearance and complete
cinematic playback were not visually validated; neither is required to infer
that the verified binding and native entry succeeded.

No missing contract, bind assertion, Ready timeout or fatal exception appears in
the captured usable startup evidence. Expected existing optional Win32/library
query failures are retained; they are not rewritten as success. This startup
observation does not validate Ready delivery under multiplayer activity.

## Storage, relay and diagnostics

Storage is `temporary-MEMFS-only`, with no IDBFS restore/write or shared user
namespace. Native resources are session-local read-only input copies. The relay
URL is `ws://127.0.0.1:8004/net1`, with the existing three-endpoint profile.
Roles are automatic through native Create Game / Join Game; the URL has **no
`netRole`**. The main single-player route and persistent profiles remain intact.

No Ready behavior, registration order, callbacks, EA messages/ACKs, VM admission,
FIFO, graphics, clocks or physics are changed in NET-4D5B-C. The passive Node
Ready trace and bootstrap controller from
[NET-4D5B-R](net4d5b-ready-stabilization.md) remain intact. Detailed WebSocket-setter
tracing is Node-only; it is not silently injected into Safari's event path.
Existing Safari `[net3-registration]`, `[net1-event] op=8`, native WSAStartup,
transport snapshots and timeout/error diagnostics remain available in Download
log. The historical missing boundary is still callback entry/identity/publication
in an actually failing run; successful traces do not fill that gap.

`net4d5b` diagnostics record the active authenticated caller/phase, last native
barrier return, per-peer original ACK/callback counts and bounded recent events.
`nativeDependencies` records selected resource/transfer/configuration/input/world
milestones after barrier returns; the existing transition snapshots record an
actual pending PC, role, native clock and VM ownership. A first selected milestone
is not necessarily the actual blocking instruction. Busy/dropped diagnostics stay
explicit and never force a VM acquisition for Download log.

Some nested manifest/console strings describe inherited layers as “readiness
only” or “15/16 only.” Those describe D3/D4B, not the effective composed policy.
The verified `net4d5b` manifest lists the exact ten authorized Loading callsites;
no runtime8/Continue/results expansion for N>2 is implied by the new group.

## Three-Safari acceptance procedure

1. Open the exact URL above in three Safari instances, without query overrides.
   Start the game normally. Use one **Create Game → TCP/IP → Client-Server**
   session and join the other two using the original Join Game flow and host
   address `10.0.0.1`.
2. Confirm that three participants are visible in the original lobby, prepare
   normally and attempt Start once. Observe whether Loading advances to the
   next screen or the race. No outcome is assumed in advance.
3. Download a log from **each of the three distinct instances** at the screen or
   wait reached. Label them HOST, CLIENT1 and CLIENT2; analysis will confirm
   native `hostRole`, local-machine index and count rather than trust filenames.
   Do not overwrite one CLIENT's log with a later export of the same instance.

No markers or console actions are needed. If startup itself fails, preserve that
instance's log instead of repeatedly retrying until success. We need the real
last completed barrier and first subsequent wait/resource dependency, not merely
that the screen unfroze. Loading, resource transfer, world/input initialization,
N-machine racing and pause/teardown behavior remain distinct acceptance gates.

## Files and retained artifacts

Only this documentation file is added in this increment. No source file or
admission policy is edited. New outputs are ignored directories:
`build/modern-glide3-net4d5bc-gpu-v1`, its synthetic served probe, the single
served game directory above, and `local/net4d5bc-review-v1` containing CPU/JS/GPU
results, native resource hashes, HTTP hashes, startup evidence and integrity.
The full game build is reused unchanged; GPU compile/link passes with only the
existing SDK pthread/memory-growth advisory. No cleanup, database access, commit,
push or multiplayer Safari test was performed.
