# Bridge gap and long-session visibility diagnostics

**Deferred following manual result:** the user confirms Full resolves the tested
geometry symptoms, except one sign's residual onset. This does not validate all
tracks or culling. The reproduction proposals below are historical, not requests.

Latest evidence: both user-provided bridge images are now accessible; the user
also reproduces the side-geometry problem at 4:3. Widescreen is not a necessary
condition. The [resource follow-up](bridge-resource-followup.md) checks the
original FRD, candidate bridge joins and LOD geometry. It supersedes the previous
aspect-ratio comparison with **one bridge reproduction and ordinary log download**
on this same build. No new live instrumentation or graphics behavior is added.

## Finding and evidence boundary

The user reports improved perceived visibility, remaining bridge onset, a blue
gap between the left hillside and double bridge, and side geometry changing
shape in motion. **No cause of that gap is demonstrated yet.** This candidate
changes observation and tests, not native visibility, geometry, projection,
textures, fog, physics, AI or resource data. The rock-patch investigation remains
deferred. No game, browser, WebDriver or GPU render was run by the agent.

The supplied `nfs3-modern-visibility-diagnostics-20261028T233500Z-browser-log-2.txt`
has 357 lines, SHA-256
`0301ad3fd48ca8e5c9ad4bab299b3c11f719d7d995bfe46b3c31251249769613`.
It spans 23:47:47.002Z to 23:51:05.356Z. Its 12 report batches end at
**23:48:43.012Z**, before the reported capture segment. Every reported effective
main-view setting is Medium (2), cutoff 275, near/far LOD 61/83. That does **not**
establish the setting later in the session. Horizon and Car Detail are High (0).
The screenshot files were not accessible during that initial log review. They
were subsequently supplied and inspected in the linked resource follow-up.

The log has no `Done-selected` or `Graphics-return` records. Their absence is
not proof that the user did not confirm or that selection failed. The config
close at 23:48:04.563Z and IndexedDB completion at 23:48:04.719Z have a changed
hash, but that hash does not reveal the View Distance field. The subsequent
renderer is 1280x720. Thirty performance samples after the last visibility
report count zero texture uploads and zero `texSubImage2D` calls. This weighs
against a new GPU upload in that tail, without identifying any missing triangle
or proving that every native resource is present. `phase=intro` is sticky manual
metadata and is not evidence that the game remained in the intro.

Earlier reports show zero temporary-buffer rejections/invalid records, FRD last
index 119 (120 blocks), pool usage 1,249,211 of 3,211,264 bytes and temporary
geometry capacity 8,388,508 bytes. `geometryUsed` is a pass-entry snapshot, **not
a high-water measurement**. These early values do not exclude a later overflow.

## View Distance: native control, confirmation and persistence

The existing [native visibility audit](native-visibility-diagnostics.md) pins
the English labels and range table against the local Modern executable.

| Stage | Verified behavior | Remaining execution evidence needed |
| --- | --- | --- |
| Control | `viewlevel` binding at 0x556730 writes DWORD 0x6fbc28: Full=0, Far=1, Medium=2, Close=3. This is separate from the resolution index. | Actual UI event in the new Safari session. |
| Done | `sub_4484bc` leaves this scalar unchanged on the accepted route; resolution adapters do not write it. | New `[visibility menu]` entries record the control and backup fields. |
| Cancel | Native cancel restores 16 DWORDs from 0x6627b0 to 0x6fbc10, including the distance backup at 0x6627c8. This is expected cancellation. | No cancellation defect is demonstrated. |
| Reopen | Executing the translated Done/reopen routines in an isolated fixture preserves every ordinal, including Full. Other menu/system dependencies are fixture stubs. | Real UI and applied-view state remain distinct. |
| Config | 8,432-byte config at 0x6fbb40 contains this DWORD at offset 0xe8. Controlled close/commit/restore tests preserve all four values byte-for-byte. | Actual saved value is now logged at restore, MEMFS close and completed IndexedDB commit. |
| Renderer input | `sub_41d620` derives view-specific cutoff and LOD. Ordinary daytime main-view Full is 500/500/500; Medium is 275/61/83. Native units are not verified meters. | Continuing `[visibility config]` and recent-window records report the state actually consumed. |

`sub_41d870` cycles the ordinal modulo four and reruns setup. It is not evidence
of automatic performance normalization. There is no proven Full-selection bug
to correct, no forced setting, and no new saved preference or database schema.
Stored bytes are explicitly labelled separately from applied renderer state.

## Geometry path and competing hypotheses

The generator still observes the same eight pinned native boundaries; no native
instruction or generated C++ was hand-edited for this task.

| Candidate cause | Code/evidence | What would distinguish it |
| --- | --- | --- |
| Native list/block eligibility | `sub_41b9b0` calls `sub_41cdc0` at 0x41babd. The current reference block selects a candidate list through its record +0xb4. A -1 entry is excluded before distance/culling. | Changes in reference block and excluded counts at the same bridge, then a targeted candidate-list investigation. This is not proof of late loading. |
| LOD changing topology | 0x41ce9b calls `sub_41aa60`; 0x41ceb5 sees the resolved LOD, including forced entries. A list can force an LOD independently of distance. | Near/mid/far and forced counts around the gap. Aggregate counts alone do not identify a specific hillside mesh. |
| Lateral/near clipping under wide FOV | `sub_41bf30` projects its bounds with focal values 0x56009c/0x5600a0, centers 0x5600a4/0x5600a8, and compares against live clip values including 0x7d34fc/0x7d350c and near reciprocal-depth bound 0x7d34f8. | Compare the same position at 640x480 and 1280x720, then isolate the rejected bounds/triangles if the symptom depends on aspect. No fixed 4:3 cutoff was demonstrated in this inspected function. |
| Upstream versus downstream geometry | Survivors reserve geometry at 0x41cf3d (`sub_4bbde0`), then traverse/build selected geometry through 0x41a970, 0x41b300, 0x41c670/0x41c9f0/0x41ca40 and 0x41c1a0. At 0x41cf45 the code tests **ECX**, loaded from the output pointer at `[EBP-0x38]`; 0x41cf47 rejects a null result. | `bufferReject` distinguishes reservation failure. Accepted routes do not prove that downstream clipping/submission produced visible pixels. A specific missing triangle has not been identified. |
| GPU depth/orientation | The bridge receives already projected geometry. Existing depth state is batched; the inspected bridge does not enable GL face culling. | There is no evidence tying a depth or winding defect to this gap. Do not change those states speculatively. |

Native Auto FOV already uses Hor+ (`sub_4dbc48`, clamped 90–107 degrees), with
derived vertical/projection values and physical clipping. A virtual 4:3 rectangle
inside that calculation is not by itself a defect. Static verification pins
projection/clip consumers to executable bytes. It does not validate every
upstream bound, authored candidate list, downstream triangle clipper or camera.
No culling is disabled, distance increased, geometry filled or fog strengthened.

## Continuous, bounded diagnostics

`src/nfs3hp/web_visibility.cpp` now keeps **six recent aggregate windows**,
normally five seconds each, and a **32-event** ring of decision/reference-block
transitions. Configuration changes split epochs before attaching new settings
to counters. Ordinary report lines continue every **30 seconds**, indefinitely,
instead of stopping after report 12. Configuration messages are rate-limited;
the recent snapshot retains the actual state even when a message is suppressed.
No per-frame logging, manual markers or new UI refresh loop is required.

Windows include effective range/LOD/settings, configured dimensions, projection
scales/centers and `clipRaw` (raw signed 32-bit representations; do not interpret
float bit patterns as integer pixels), plus native rejection/allocation counters.
Accepted routes are not a count of visible triangles. Unknown view pointers use
the existing third slot; this is not a full per-object GPU debugger.

Every publication has `publishedAtMs`; the ordinary **Download log** button adds
`[visibility recent]` with `readAtMs` and the latest published windows. Their
difference exposes stale data when rendering is paused or no view pass completes.
Download does not ask the worker to run, block on it or invoke the game.
The 65,536-byte single-writer snapshot uses lock-free atomic bytes and version
checks, including release/acquire ordering for overlapping publications. A reader
makes one attempt and reports Empty/Busy/error explicitly instead of spinning.

`web/visibility-log.js` keeps native visibility messages separately, at most
**128 lines / 262,144 UTF-16 code units**, merges them chronologically for download,
and reports discarded history. Existing error/performance recording is retained;
the new bound is not a claim that the pre-existing whole-session performance log
is globally bounded. The live preview retains its existing bounded cadence.

## Candidate and technical checks

Build **nfs3-modern-bridge-diagnostics-20261029T001227Z**, separate directory
`build/web-modern-bridge-diagnostics`, remains at
**http://127.0.0.1:8001/nfs3hp.html**. Existing modes through 1280x720 remain.
Release compile/link succeeds with the existing optimization/diagnostic profile;
Debug remains separate. The original visibility artifact is preserved.

Checks performed outside any browser/game:

- Actual translated range/LOD fixture: 48 setups and 60 boundaries, observer
  CPU/FPU/flags/image preservation and rejection classes.
- Fifteen-minute **simulated diagnostic clock**, bounded six-window rollover,
  late Full transition and separate old/new configuration epochs. This is not
  a fifteen-minute game run.
- Controlled pthread writer/read interleaving with a condition-variable gate;
  Busy during publication, coherent read after completion and fixed-capacity
  rejection, without sleeps or game main. The actual native exported JSON is
  parsed independently in Node, checking rollover and old/new epoch counters.
- Actual translated Graphics Done/reopen and cancel fixture; all four distance
  values and six supported resolution roundtrips. Native config byte roundtrip
  plus controlled storage-controller commit/restore for each distance value.
- Bounded launcher history, one-shot snapshot capture, explicit malformed/busy
  cases; existing fog/storage/fullscreen/launcher tests with simulated DOMs.
- 32 Python tests; existing sampler/atlas/fog/video/config WASM probes; pinned
  widescreen and culling PE boundary checks.
- Final compiled runtime initialization, pthread pool and all 972 packaged asset
  hashes (478,688,189 bytes), without invoking game main. The actual snapshot
  export reports `waiting-for-native-view` before any game pass.

HTTP integrity and exact source/artifact fingerprints are recorded under ignored
`local/bridge-diagnostics/`. The same 60 unsupported CRT sites retain fatal
diagnostics; Credits → More remains deferred. No commits or push are made.

Files changed for this follow-up, separately from all preserved earlier work:

- Native observation/publication: `src/nfs3hp/web_visibility.h/.cpp`,
  `include/lib/diagnosticsnapshot.h`, `src/nfs3hp/web_video_modes.cpp` (menu log).
- Launcher/storage: `web/visibility-log.js`, `web/shell.html`,
  `web/user-storage.js`, `cmake/Web.cmake`.
- Checks: `tests/web_visibility.cpp`, `tests/web_video_selection.cpp`,
  `scripts/check-visibility-log.cjs`, `scripts/check-video-settings-storage.cjs`,
  `scripts/check-web-build.cjs`.
- Documentation: this file, `docs/native-visibility-diagnostics.md`,
  `docs/manual-validation.md`, `docs/modern-active-development.md`,
  `docs/modern-graphics-audit.md`, `docs/local-storage.md`.

## Historical manual comparison (superseded; do not repeat)

In Safari, reload the URL and verify the new build ID. Compare **640x480 versus
1280x720** at the same double bridge, with identical car, camera, weather,
View Distance **Full** (Done, then reopen Graphics to check), and fixed Fog
Original or Off chosen explicitly by the user. Do not change detail/horizon
between passes. Restart the short attempt if needed to apply the resolution.

For each resolution, drive the same short approach and stop at the same road
position/facing where the hillside gap appears, without pausing. Download the
ordinary log and take one capture. Return the two logs and same-position images,
and say whether the gap/side deformation is present in both or only widescreen.
If movement is essential to show the shape change, one 15–30-second clip of that
bridge approach can replace the stills. No phase marker, diagnostic button,
full race, extra fog comparison or rock-wall investigation is requested.

The next correction depends on this evidence. A wide-only gap prioritizes
the relevant bound/triangle-clip path; a shared gap at the same native block
prioritizes candidate-list/LOD geometry. Neither outcome alone establishes a fix.
