# 720p transient scheduler debt and native side-geometry review

Latest user follow-up: with030658Z, **View Distance Full removes the tested abrupt
side-geometry changes**, but the user reports slowness and Download log failed.
There is no Full timing log or definitive geometry cause. The Medium/Full paired
request below is superseded; do not repeat it or continue side-geometry tracing
unless the symptom returns with Full. See [download repair and Full measurement](modern-glide3-full-download-repair.md):
preview033833Z repairs export and adds one inclusive native-block timing scope;
no speculative rendering/timing/quality change. One manual Full run is pending.


## Scope and input evidence

User race log: `nfs3-glide3-game-preview-20261101T015835Z-browser-log.txt`,
677 lines /478,345 bytes, SHA-256
`ce1a7c7bebc74866973f5d9a32cc3deb387801c05ea8b786ad42be48fa9a33da`.
Read in full; original file retained unchanged. Analysis outputs remain ignored
under `local/glide3-feasibility/`. No race is automated.

The user reports abrupt side-geometry changes at720p. No screenshot or triangle
capture from this particular session identifies a missing polygon. Prior Full
observations concern the tested Modern/Glide2 scene, not all culling or circuits.
The black sky band was previously manually fixed with `alpha=false`; that does
not certify cutout edges, shadows, mirror transparency or menu compositing.

## Transient delay: demonstrated mechanism, incomplete load attribution

The final current-configuration observer has97.349 valid real seconds versus
96.34375 native world/lap seconds: ratio0.9896737511, endpoint bound±0.0008251762.
It is outside the bound. Independent displayed-HUD measurements give97.29473975
real versus96.3125 game seconds, ratio0.9899044928, also outside their bound.
There are6,166 observed world updates and6,167 presentation requests; neither
count establishes unique visible frames. Countdown7.9s and two brief visibility
boundaries are excluded; no active pause/configuration discontinuity is recorded.
Two car/lap-association boundaries do not mean two completed laps.

Fifteen of18 complete windows are inside their individual endpoint bounds.
Most windows run at approximately real time. Around the episode, publication
UTC timestamps and their **independent worker-clock** windows are:

| Publication | Valid real s | Native world s | Ratio | Peak native debt ms | Deadline resets |
| --- | ---: | ---: | ---: | ---: | ---: |
|02:49:48.587 |5.000280029 |5 |0.999944 |3 |0 |
|02:49:53.587 |5.000520020 |4.703125 |0.940527 |300 |0 |
|02:49:58.587 |5.004539795 |3.953125 |0.789908 |1004 |1 |
|02:50:03.587 |5.002020264 |4.984375 |0.996472 |439 |0 |
|02:50:08.587 |5.005139893 |5.34375 |1.067652 |364 |0 |
|02:50:13.587 |5.007020020 |5.03125 |1.004839 |23 |0 |

Subsequent windows settle near1 with0–3ms sampled debt. The partial recovery
does not regain the approximately1.00525s final world-clock deficit. This is a
**transient delay with a remaining offset**, not sustained slow simulation and
not complete720p speed validation.

Native `0x48ed30` accumulates a16.16-ms period (512000/65536 =7.8125ms,
128Hz timer; the world clock remains64 ticks/s). At `0x48ed7d..0x48ed8c`, signed
`deadline-now-1 < -1000` enters a branch that sets the next deadline to a fresh
`timeGetTime()+1` and increments `0x55e2d0`. That counter advances exactly once
in the0.79 window. This demonstrates the native debt-discard mechanism here,
consistent with the remaining one-second loss. No hook mismatch, counter reset,
input backlog/resync or positive sampled target-minus-cursor is recorded.
The ordinary native update loop can perform multiple updates; the observed
one-update-per-swap histogram does not prove a hard one-update limit.

The corresponding eligible **UI/backend five-second buckets** show:

| Metric |02:49:48 |02:49:58 |
| --- | ---: | ---: |
|Presentation calls |320 |267 |
|Requested triangles |1,652,491 |1,918,827 |
|Actual GL draws |91,260 |125,093 |
|Instrumented C GL entries |708,134 |985,798 |
|Texture source changes |114,392 |164,842 |
|Full / delta state applications |320 /83,388 |267 /119,063 |
|Context acquire/release pairs |960 |801 |
|VM wait total ms |2550.33 |5338.57 |
|VM hold total ms |4418.46 |4718.97 |
|Timer VM-lateness total / max ms |1914.48 /7.1 |4462.77 /19.459 |
|Host timer deadline-lateness max ms |2.02 |1.739 |
|Graphics gate wait total ms |0.238 |0.2 |
|Bridge dispatch elapsed ms |3358.094 |3354.841 |
|Proxy wait elapsed ms |226.52 |262.25 |
|World-update elapsed ms |44.668 |48.705 |
|Presentation elapsed ms |63.531 |66.715 |

Per-presentation triangles rise about39%, draws64%, source changes73%, GL entries
67%. Context acquisitions remain three per presentation; uniform lookups remain
zero. Instrumented GL entries are C entry calls, not all synchronous proxies or
completed GPU operations. GL-state/binding/transfer/draw breakdown is retained
in the supplied log. Context-lease timing counts both acquisition and release;
its count is twice the number of pairs.

The timer is demonstrably delayed at VM acquisition while VM-held graphical work
increases. **Do not sum** VM wait/hold, dispatch, draw, proxy, presentation or
callback totals: they are nested elapsed measurements and/or span different
threads. VM wait can exceed the bucket wall duration. Worker clock windows and
UI cost buckets are correlated but not atomic or exactly aligned. There is no
GPU execution timer or per-operation exclusive CPU attribution here.

These buckets contain no texture uploads, GPU readbacks or explicit `grFinish`;
file-read time remains below1ms and DOM log refresh about0.12ms. They do not
support a loading/readback/logging explanation for this episode. The native
fixed-state acquisition path and actual GPU/CPU cost still cannot be separated
fully. No synchronization is removed and no speculative optimization applied.
Fullscreen was inactive during the episode; it starts at02:50:21.737 afterwards.
Backing stays1280×720. CSS960×540/DPR2 does not multiply the internal resolution.

## Configuration and native terrain/block LOD

The log proves Done/reopen of1280×720 and real target/drawing-buffer/viewport/
canvas backing1280×720. It records High Car Detail, Rear View Detail, Horizon
and Effects, **View Distance Medium (index2)** throughout active measurement.
It does not show an attempted Full selection that was rejected, nor establish
a new menu bug. No reload persistence is promised in temporary MEMFS.

The unchanged Modern menu binding `viewlevel` at0x556730 points to DWORD
0x6fbc28: Full0, Far1, Medium2, Close3. This same memory belongs to the native
configuration block0x6fbb40 at offset0xe8; it is not an independent second
preference. Accepted `sub_4484bc` Done preserves it. Native Cancel restores the
16-DWORD backup0x6627b0→0x6fbc10, including distance backup0x6627c8. Resolution
adapters neither normalize nor overwrite it. Existing config and menu/resource
analysis is reused, not attributed to IndexedDB.

Native `sub_41d620` consumes that field; the ordinary daytime main-view ranges
are independently verified by executing its translated instructions:

| View Distance | Block cutoff | Near LOD threshold | Far LOD threshold |
| --- | ---: | ---: | ---: |
|Full |500 |500 |500 |
|Far |500 |110 |150 |
|Medium |275 |61 |83 |
|Close |200 |44 |60 |

These are native coordinate units, not verified metres. Night/special-view
scales and forced-list LODs are separate. `sub_41aa60` returnsLOD0 beyond the far
threshold,LOD1 between thresholds andLOD2 within the near threshold; equality
selects the nearer level. `sub_41cdc0` also applies list membership, distance,
geometric bounds and buffer reservation. Its552e20 LOD rows select terrain
chunk pairs0/1,2/3,4/5 with different partitions. Fixed objects have separate
chunks. Horizon controls are not equivalent to these terrain/block thresholds.

Thus a native LOD change before any THRASH call is a concrete hypothesis for
sides that alter on approach at Medium. Loaded FRD/MEMFS data do not imply
selection for drawing or GPU texture residency. No new-session witness yet
relates the observed side to a particular block/LOD transition. Subsequent
transform/clipping/draw corruption is therefore **not excluded**. No resource
seam, texture fault, widescreen-only bug or backend loss is asserted.

## Bounded observation added, no graphical/timing correction

A preview-only adapter inserts three const-CPU observer calls before pinned
instructions in the generated copy; the original translator output is not
edited manually. Removing the calls/include restores the original source
byte-for-byte. The old eight-point `NFS_WEB_VISIBILITY_TRACE` remains OFF.

| Native point | Question answered |
| --- | --- |
|41cdc0 entry | Which actual main/secondary view, reference block, memory setting and effective cutoff/LOD ranges are being consumed? |
|41ceb5 before IMUL | Which candidate block and final automatic/list/mirror-adjusted LOD survives list/distance/geometric selection? |
|41cf47 before JZ | Was that selection's geometry-buffer reservation accepted or rejected? |

Selected/reserved does **not** mean emitted to THRASH or rasterized by GPU.
Only an actual correlation with the user's affected section would justify
following that block further down the chain. No extra per-triangle GL query,
capture, synchronization, global rejection trace or manual phase marker is
introduced. Native View Distance at enumeration/Done/reopen is logged through
the already-existing menu event points in this experimental profile only.

`nativeVisibility` accompanies existing five-second and fresh Download log race
snapshots. Two fixed view slots retain configuration/native-epoch counters,
per-block last-selected LOD (up to512 diagnostic slots) and a32-event ring.
Unknown view pointers are counted without dereferencing them; out-of-diagnostic-
bounds blocks are counted without changing native selection. No engine capacity
is changed. Ring events give tick, reference/candidate block, old/new LOD,
forced flag and squared native distance, plus explicit epoch/configuration
context. No per-frame log/heap allocation/clock/lock/GPU operation occurs in
these three callbacks. Allocation/serialization uses the existing publication
boundary. Native range changes drop explicitly labelled partial old counts;
graphics configuration changes reset the audit. Old log windows retain their
own graphics configuration, so Medium and Full are not relabelled or combined.

No physics, frequency, timer, pacing, state, quality, distance or culling change.
All batching, context ownership, synchronization, `alpha=false`,720p backing,
proportional fullscreen, formats and lifetime guarantees are retained. Remaining
visual defects,60 game/21 DLL CRT sites, Credits→More, residual sign and brown
rock remain deferred/separate.

## Prepared preview and validation

Preview **nfs3-glide3-game-preview-20261101T030658Z**:

<http://127.0.0.1:8001/glide3-game-preview/nfs3-glide3-game-preview-20261101T030658Z/nfs3hp.html>

Temporary MEMFS, no restore/write/migration of real saves. Separate generation
`build/modern-glide3-game-generation-v13`, unchanged driver generation-v7 and
reference resources. Main and older preview artifact hashes remain checked.
Source/build/artifact manifests distinguish this from015835Z. Release O3/g2,
ASSERTIONS1/pthreads/SIMD; Debug remains separate. Existing large-data and
pthread/memory-growth warnings remain visible.

Technical validation completed:

-98 Python/native tests pass. After the final test-only additions, the36-case
  ModernGlide3 group and two pinned visibility tests pass again. Native image
  fingerprints, instruction boundaries and menu label/binding consumers agree.
- The new audit tests verify const CPU/guest memory, Medium→Full epochs,
  accepted/rejected reservations, independent view ranges/counts, fixed32-event
  history, unknown views, diagnostic bounds, window/configuration reset and JSON
  parsing. Removing adapter calls reproduces the original generated source.
- Node/WASM executes48 actual native range setups and60 native LOD boundaries,
  plus the existing controlled snapshot concurrency/long-window tests. Real SDL
  guest threads/TLS/VM/retirement tests and all eight isolated DLL ABI/lifecycle/
  catalogue checks pass. Temporary launcher and fullscreen DOM tests pass.
- All eleven isolated Safari26.2 GPU regression scenarios pass, including the
  expected explicit stop at the intentional-error boundary: video modes,
  lifecycle/LFB, normal texture pattern, uniform/error queries, TMU reuse,
  menu-sequence pattern, native/serialized scopes and batching/full-vs-delta A/B.
  RGB565, ARGB1555, ARGB4444, lines, fog, alpha, depth and opaque sky checks are
  retained. Four batching and four delta-state comparisons each retain exact
  full-target RGBA equality. These are synthetic/real-DLL tests, not race pixels.
- Integrated Safari startup: Start, one permitted native intro Escape and only
  automatic-menu observation. Three stable windows complete with no recorded
  fatal/snapshot error. The fresh observer has reason1, zero valid race seconds
  and unobserved native race views, as expected. No game option/race/fullscreen
  input or screenshot is automated. Menu request rate is not a720p race result.
- The new manifest has298 source fingerprints and the audit is an actual
  compiled header dependency. The rebuilt GPU probe contains the new core's
  build identifier. HTTP streams match all five new preview artifact hashes;
  the four main artifacts and five artifacts of each protected221253Z/015835Z
  preview remain intact. COOP/COEP isolation headers are present on port8001.
- `git diff --check` passes. No commit or push. No new manual result is claimed.

Only the preview adapter/observer, its bounded audit, existing menu diagnostics,
focused tests and these reports change in this increment. Renderer, timer and
scheduler implementations are unchanged. Technical results do not certify the
user's side geometry, Full performance, audible quality or Windows parity.

One focused manual matched comparison, no full race or markers:

1. Use1280×720 and the same car, Hometown route, camera, weather and High settings.
   Keep Fog Original. Explicitly select **View Distance Medium → Done → reopen**
   to check the value. Drive the affected side section for roughly45s after GO,
   without pausing or changing tab; note whether the side changes still occur.
2. Without reloading the web page, return through the game's normal menus. Change only **View Distance Full →
   Done → reopen**, then repeat that same starting section/route for roughly45s.
   Download the log while still in this second run. No stopwatch/console/marker
   is required. This single log retains the earlier configuration's windows and
   the second run's fresh snapshot. Report Medium versus Full for the same side.

The paired run tests native LOD/configuration and the transient scheduler under
equivalent conditions; Full may legitimately increase drawing work. A result
from a different segment/configuration cannot alone identify a performance fix
or exclude downstream geometry defects. No further screenshot/video is requested
at this stage. No race was run by the agent; no manual result is predeclared.
