# Manual browser race validation

## Glide3 native Full HD — user acceptance

Build **nfs3-glide3-1080-preview-20261102T204955Z** is manually accepted in
Safari for a real1920x1080 race with High, Full View Distance, Fog Original and
the mirror enabled. The user's acceptance summary reports93.24 valid real
seconds, simulation/real0.999982x and zero discontinuities. The car, circuit,
HUD, rear-view mirror and minimap were visually satisfactory. Persistence and
restoration of1920x1080 after Safari reload, and manual1280x720 regression, are
explicitly accepted.

These are user results, not an automated race or a new independent parsing of
the acceptance log. They do not certify every vehicle/circuit/camera/weather
combination, all physics or Windows visual parity. Technical GPU/native-menu/
LFB/failure tests and implementation details are documented separately in
[the Full HD report](modern-glide3-1080.md). Historical pending statements below
refer to their earlier builds and must not replace this scoped acceptance.

## Glide3 persistent settings — user confirmation

The user confirms persistence of the player name, Graphics settings and Audio
settings in Glide3. This follow-up does not enumerate every setting, identify a
new build, attach a new log, or establish retention across restarting Safari.
Native progress saves, record-table changes, ghosts and replay playback remain
separate unvalidated flows. See the [save coverage comparison](modern-glide3-save-coverage.md).

The entries below retain their earlier evidence and historical scope.

Current Full follow-up: [Full720p performance and owned texture parameters](modern-glide3-full-performance.md).
The user's033833Z record confirms High/Full/Fog Original at1280×720 and sustained
under-speed simulation in this sample (world/real0.721542,31 native debt resets).
Preview044100Z removes repeated per-object filter/wrap setters only inside proven
graphics ownership. Real-THRASH synthetic A/B cuts GL entries42.53% with identical
full GPU RGBA, draws and vertex bytes; race improvement is not predeclared.
One same-configuration Full manual run is pending. Clocks/quality/download/main
and real saves remain unchanged; no further Medium/Full comparison is requested.


Latest033833Z follow-up: the user confirms downloads resumed after restarting
Safari without a code/build change. The actual549,490-byte log is readable and
all structured summaries parse, with no snapshot error. All300 source hashes
still match033833Z; only ignored diagnostic probes were created afterwards,
so no download change needs reverting. Existing exception/coherence safeguards
are retained. See [the successful export and revert review](modern-glide3-full-download-repair.md).
The supplied Full/High/1280×720 sample records a0.721542 world/real ratio and31
native deadline resets; Full performance remains open. No new build, engine
change, race automation, further comparison request, commit or push.


Latest user follow-up: with030658Z, **View Distance Full removes the tested abrupt
side-geometry changes**, but the user reports slowness and Download log failed.
There is no Full timing log or definitive geometry cause. The Medium/Full paired
request below is superseded; do not repeat it or continue side-geometry tracing
unless the symptom returns with Full. See [download repair and Full measurement](modern-glide3-full-download-repair.md):
preview033833Z repairs export and adds one inclusive native-block timing scope;
no speculative rendering/timing/quality change. One manual Full run is pending.


## Modern Glide3 720p — transient delay and Medium side geometry

User log **nfs3-glide3-game-preview-20261101T015835Z** records97.349 valid real
seconds /96.34375 world seconds, ratio0.9896737511 outside its endpoint bound.
Most windows are near real time; a0.79 window, one native >1s debt reset and
partial recovery leave a1.00525s offset. This is not sustained slowdown or
complete timing validation. The user also reports side geometry changing on
approach. The observed configuration is1280×720, High Car/Rear View/Horizon/
Effects and **View Distance Medium**, not Full. Full previously corrected the
tested Modern/Glide2 geometry symptoms; that is not a general culling result.

See [the incident review](modern-glide3-720-incident-review.md) for verified native
controls, limits of attribution and preview030658Z's bounded observations.
No timing/rendering fix is claimed. A single same-route Medium/Full comparison
is pending; no race was automated and real saved settings remain untouched.


## Clamp candidate — user manual result

**nfs3-modern-texture-clamp-20261029T025113Z** adapts Wrap/Clamp independently
per axis after inspecting the local Modern Glide3x/nGlide reference. See
[Windows graphics parity](windows-graphics-parity.md) for version/hash evidence,
limits and technical evidence. The user manually tested this build and reported
no anomalies. This is a scoped manual observation, not exhaustive validation of
all materials, addressing states, tracks or cameras, nor a new completed-race
claim. No further clamp test is requested. CPU/isolated WASM and HTTP checks are
separate from this user observation. Saved
settings/resources and 1280x720 remain unchanged; no mipmapping is activated.

## User validation of the Advanced-only Fog menu

The user manually tested **nfs3-modern-fog-advanced-20261029T015505Z** in Safari
and confirms Fog appears only in Advanced Graphics, with Off, Original, Medium,
High and Extreme. Selection, confirmation, cancellation and persistence passed
the requested manual test. This does not establish original-renderer visual
fidelity or a completed race in that build.

With the current graphics settings the user no longer reproduces the brown
patch or the reported geometry problems. Their cause is not demonstrated;
neither the bilinear correction nor View Distance Full is claimed to fix all
symptoms or all culling/tracks. Those investigations are stopped unless a new
reproduction justifies reopening them. One sign's residual onset remains deferred.
CRT60 and Options → Credits → More also remain deferred.

Before the graphics checkpoint, temporary queued-atlas scans and armed material
captures are compiled out by default with `NFS_WEB_TEXTURE_TRACE=OFF`. Optional
visibility hooks remain off; complete table/sample fog traces remain opt-in.
Bounded state/upload summaries, fatal errors and isolated diagnostic tests remain.
This changes diagnostic execution only, not rendering/sampling/fog, but a rebuilt
artifact is distinct from the manually tested build above. It has technical
checks only until the user tests it; no automatic Safari validation is inferred.

## Full visibility observation and five-level Fog candidate

The user confirms that **View Distance = Full** resolves the reported bridge/
hillside geometry problems in their tested Safari configuration, with residual
onset seen only on one sign. This does not validate every track, camera, culling
path or mode. Visibility and the sign are explicitly deferred; no further bridge
reproduction, marker or aspect comparison is requested.

The active task is [five-level Fog in Advanced Graphics](in-game-fog-menu.md), candidate
**nfs3-modern-fog-advanced-20261029T015505Z**. The external selector is removed and
technical menu/math/storage tests pass. The later user confirmation above
validates menu selection/confirmation/cancellation/persistence for this build;
original-renderer visual fidelity remains unproven.
The user reported duplicate Fog controls in the preceding menu candidate.
The new staging has none in main/pause Graphics and exactly one five-level
selector in Advanced; original main row/link order is restored. Nested Done
remains provisional until parent Done; cancellation discards the appropriate
scope. The user confirms the requested layout/workflow check passed.
No game/browser was run by the agent and no completed race is attributed to it.

## Bridge images and 4:3 reproduction

The two images subsequently supplied by the user were opened as local files.
The second shows the left hillside/bridge sky wedge clearly. They are different
positions and are not used as a same-position A/B. The user separately confirms
the side-geometry problem in 4:3, so widescreen is not required to reproduce it.
The previous aspect comparison is withdrawn as a requirement. No cause or fix
is established, and no new game/browser session was run by the agent.
The [resource follow-up](bridge-resource-followup.md) identifies candidate FRD
joins, verifies original/staged identity and awaits only the recent native log
at the gap from the current continuing-diagnostics build. Existing images suffice.

## Native visibility diagnosis pending

The user reports improved perceived visibility, remaining bridge onset, a blue
gap between the left hillside and double bridge, and side geometry changing
shape. These are manual observations, not an identified port correction.
The supplied log from **nfs3-modern-visibility-diagnostics-20261028T233500Z**
ends native reports at 23:48:43.012Z, while the session continues to 23:51:05.356Z.
Earlier reports show Medium (2), Horizon/Car Detail High (0); the late setting
and Full confirmation are not established. No screenshots were available at
accessible paths with this log. No specific tree/triangle is tied to a rejection.

The [bridge follow-up](bridge-geometry-diagnostics.md), candidate
**nfs3-modern-bridge-diagnostics-20261029T001227Z**, retains native behavior and
awaits one same-position 640x480/1280x720 comparison. Its diagnostics continue
for long sessions and include the recent native window on ordinary Download log.
That aspect comparison was superseded by the later 4:3 reproduction above.
No game/browser was run by the agent. The rock investigation remains deferred;
manual diagnostic markers and a complete race are not requested.

## Rock transition and distant objects remain unresolved

The user reports persistent brown-patch onset on the right rock wall and distant
object appearance with **nfs3-modern-texture-diagnostics-20261028T223703Z**.
The bilinear correction did not establish resolution of either symptom. Their
new log has disjoint fresh loading tiles and 73.252 seconds with zero measured
texture uploads; pending vertex counts alone are not atlas-overwrite evidence.
See [focused follow-up](rock-transition-diagnostics.md). That rock test is now
deferred; the active visibility task does not request diagnostic markers.

## Table-fog appearance sample

For **nfs3-modern-fog-20261028T014837Z**, the user reports a subtle fog effect in
Safari, more visible in fullscreen, with graphics settings High. Their excerpts
show table mode 2 / color 0xff86868c and reciprocal-W samples, alongside other
Off/no-table intervals. No complete table was provided in this request.
This is a limited appearance observation, not proof of original-renderer intensity
fidelity, every pass/camera or a complete race.

The user subsequently supplied the full log from
**nfs3-modern-fog-verification-20261028T022245Z**. Independent numerical analysis
verifies two complete tables and 18 samples (six active, twelve disabled), with
maximum absolute error below 1e-7 against both logged CPU predictions. These
are not GPU readbacks. No original-fog numerical defect is demonstrated.
[Four web fog levels](fog-levels.md), candidate
**nfs3-modern-fog-levels-20261028T113513Z**: the user now confirms a visible
Original → Medium → High increase. Their full log records application and
completed IndexedDB writes for Medium and High. Restoration after reload remains
unconfirmed. No completed race or new audible assessment is claimed. Their
object-pop/texture-motion report also covers earlier builds; the separate
[object/texture diagnosis](object-texture-diagnostics.md) does not assume one cause.

## Internal 1280x720 rendering and video-setting retention

The user manually validated **nfs3-modern-720-20261028T011421Z** in Safari.
Their log summary confirms real 1280x720 target, viewport, drawing buffer and
backing, with no abort, assertion or fatal exception. Their capture assessment
reports good-looking image, HUD and rear-view mirror. The user also confirms
fullscreen, Graphics retaining 1280x720 after reopening and after a browser
reload, and working controls and audio in the tested session.

No separate raw log or image was attached to this request. This records the
user's evidence and listening assessment, not a fresh agent file/image audit or
an inference from audio metrics. The agent ran no game or browser. Technical
probes are recorded separately in [the 720 implementation](internal-resolution-720.md).
**No completed race, all-camera, all-track or all-mode validation is claimed.**

## Widescreen and explicit mode selection

The user confirms **nfs3-modern-mode-selection-20261028T004747Z** works in
Safari: 856x480 remains selected after Done and reopening Graphics. Their
evidence summary reports Glide enum 10, actual 856x480 target, viewport, drawing
buffer and backing in a race, fullscreen retaining the active aspect, a complete
HUD and apparently greater lateral coverage, with no abort or fatal exception.
No separate raw log/capture files were attached for an independent audit here;
these observations are attributed to the user's report. The agent ran no game
startup or browser and did not inspect images.

This validates the reported selection/application and display sample only.
**No completed race, all-camera coverage, culling across all tracks, separate
audible-quality assessment or reload-retention result is claimed for this build.**
See [mode selection](video-mode-selection.md) and [native 856 analysis](widescreen-856.md)
for the preceding reproducible failure, technical tests and remaining limits.

## Internal 800x600 rendering and transitions

The user manually tested **nfs3-modern-800-20261027T185848Z** in Safari and
confirmed that 800x600, race entry, return to the menu, fullscreen and return
to 640x480 look correct. The user reports that the captures show the complete
HUD without obvious cropping.

The supplied log summary reports real target, drawing buffer, canvas backing
and viewport dimensions of 800x600; fullscreen retained the internal resolution,
the later 640x480 transition was correct, and no abort, assertion or fatal
exception was recorded. No separate raw log or images were attached to this
request. These details are attributed to the user's evidence summary; no new
browser execution or visual inspection was performed by the agent.

**No completed race is attributed to this build.** This evidence does not
separately establish resolution retention after reload, audible quality, other
cameras/configurations or widescreen. See [800x600 implementation and technical
checks](internal-resolution-800.md).

## Launcher fullscreen

The user manually tested **nfs3-modern-fullscreen-20261027T182458Z** in Safari
and confirmed entering/exiting fullscreen as expected and a good-looking image.
The display used was in portrait orientation, explaining the unused black bands.

The accompanying user-provided log summary reports four fullscreen entries and
exits, a 640×480 backing canvas during the game, 800×600 CSS presentation in the
window and 1080×810 in fullscreen, key releases on focus loss, and no recorded
abort/assertion/fatal exception. No separate raw log was attached to this request;
these log details are attributed to the supplied summary, not a fresh file audit.

This validates the reported display behavior only. **No completed race is
attributed to this build**, and the precise interaction of browser Escape with
game menu cancellation was not separately demonstrated. It does not validate
800×600 internal rendering, other browsers or audible quality. See
[the fullscreen implementation](fullscreen-launcher.md) for technical checks.

## Player settings and Audio menu persistence

The user manually tested **nfs3-modern-storage-fixed-20261026T225248Z** in Safari
and confirmed both:

- The player name survives OK, completed saving and a browser reload.
- Options → Audio works, and changed Audio settings survive reloading.

This is user validation through the real game UI. It is separate from the
synthetic IndexedDB tests, automated native-input name test, build/package checks
and runtime probes described in [local storage](local-storage.md) and
[the regression investigation](storage-regression-diagnostics.md).
No completed race, audible-quality assessment, other menu/settings paths,
retention across restarting Safari or other browser was confirmed for this build.
The report does not separately validate every player-name editor path.

The earlier **nfs3-modern-storage-20261025T235943Z** failed to retain the name and
crashed in Audio; its exact artifacts remain preserved for diagnosis.

**Deferred, low priority:** the user reports a freeze at
**Options → Credits → More**. Its cause is unknown. It is explicitly postponed;
this checkpoint records the report without reproducing, investigating or fixing
that path. The persistence and subsequent CRT tasks must not expand into it.

## VirtualProtect: manual startup and driving sample

The user tested **nfs3-modern-memory-protection-20261025T225125Z** in Safari
and confirmed startup, navigation, player-name input, race entry, driving and
audio worked well. **A completed race was not reported for this build.** This
observation applies only to that session/configuration; car/course/mode were not
specified. The listening result is the user's observation, not an audio metric.

The accompanying user-provided log summary describes about 78 seconds, matching
page/server/WASM IDs, no recorded abort/assertion/fatal exception and zero counted
source-short audio samples. Known failed file probes remain. No separate new log
path was available for independent inspection during this checkpoint review;
these details are attributed to that summary. Neither it nor the technical Glide
startup proves execution or compatibility of the software VirtualProtect consumer.
See [VirtualProtect contract](virtual-protect-contract.md) for controlled tests,
source/build traceability and the explicit lack of permission enforcement.

## Window geometry: browser resize

On 2026-10-25 the user confirmed that
**nfs3-modern-geometry-20261025T192733Z** preserves display proportions when
resizing Safari. This validates that observed resize behavior only; the user
did not report completing a race or evaluating audio with this build.

The user's accompanying log summary reports matching page/server/WASM IDs,
SetWindowPos applying a 640x480 client and virtual origin 80,60, no recorded
abort/assertion/fatal exception, and zero counted source-short audio samples.
No new attachment path was available during the checkpoint review, so that
summary is attributed to the user rather than presented as a fresh file audit.
The preceding local technical Safari logs independently show the matching IDs
and applied geometry. Audio counters do not establish audible correctness.
See [window geometry diagnostics](window-geometry-diagnostics.md) for the
controlled before/after tests and remaining coverage limits.

## DirectSound lifecycle: in-game restart and consecutive races

On 2026-10-25 the user manually validated
**nfs3-modern-audio-lifecycle-20261025T182652Z** in **Safari 26.2**, in two sessions:

1. Approximately five minutes racing, an in-game restart without reloading the
   web page, and correct audio after the restart.
2. A completed race followed by starting another race without reloading, with
   correct sound throughout.

The user drove/completed the race and evaluated sound. Neither automation nor
audio counters establishes those manual results. Car, course, mode, laps and
audio settings were not supplied as separate metadata; do not generalize to
untested configurations or indefinitely repeated sessions.

Both supplied logs identify the same page/server/WASM/worker build, contain no
recorded abort, assertion or fatal exception, and report zero source-short audio
bytes/events in the captured snapshots. This supports the manual observations
but does not replace listening or independently prove a finish screen.

| Local evidence file (not committed) | Bytes | SHA-256 |
| --- | ---: | --- |
| nfs3-modern-audio-lifecycle-20261025T182652Z-browser-log.txt | 482399 | 8bc3fe97f126dd2cf0a43e323f7b8e53b1898c91e1acef0b8406d6dbda50ee87 |
| nfs3-modern-audio-lifecycle-20261025T182652Z-browser-log-3.txt | 381831 | 7764ccbdabd2a6d2a5cc923d70acc1b33a98ef98a9f9c8720dfc7ab69f980307 |

Copies/read-only summaries are under ignored `local/geometry-contract-us2pk4ty/`.
The tested four artifact hashes were verified before the checkpoint, and all
149 engine object dependency records were inspected: none of 1,318 project
source/header dependency entries was newer than its object. No tested artifact
was rebuilt for this checkpoint. See [DirectSound diagnostics](directsound-lifecycle-diagnostics.md)
for source locations, controlled technical tests and their separate limits.

## Modern runtime and repeated-race session

On 2026-10-25 the user manually tested **nfs3-modern-perf-20261025T142100Z**
in **Safari 26.2**: the first race was completed correctly, a second race was
started and left running with the car stationary, and more than ten minutes
of stable execution were observed. The user reported no crash, hang or audible
problem in that session. Automation did not complete either race.

This applies only to the session and configurations actually tested. Car, course,
mode, lap count and audio settings were not supplied as separate manual metadata.
The listening report is a human observation, not an inference from audio counters.
It does not establish the camera sound, every PlaySoundA mode, all CRT paths,
other configurations, durable saves or indefinite repeated-session stability.

The supplied browser log is retained locally as evidence, not committed. The
source and artifact review before the checkpoint found matching build hashes
and no project source/header dependency newer than the compiled engine objects.
The tested artifacts were preserved without rebuilding them.

## Modern Patch milestone

On 2026-10-25 the user reported completing a full Modern Patch race without
problems in **Safari 26.2**, using **nfs3-modern-stack-fixed-20261025T132916Z**.
The user drove and completed this race manually; automation did not complete it.
This is the completed-race acceptance evidence for that build and tested run.

The report does not specify the manually selected car, track, mode, lap count or
audio settings. Do not substitute the earlier automated Corvette B / Hometown
stationary samples for that missing metadata, or generalize to other configurations.
The user's report is the manual observation; audio counters alone do not establish
audible correctness, and no separate detailed listening report was supplied.

At that validated checkpoint, the build has 60 fatal unsupported CRT instruction sites (LES, FNSAVE,
FRSTOR and INT 6) and PlaySoundA returns FALSE for sound requests. The successful
race does not establish compatibility of those unexercised paths. Other game
audio uses its existing backend. See [Modern race-loop diagnostics](modern-race-stack-diagnostics.md)
for the translation correction and the distinct partial automated observations.

## Original milestone (historical)

On 2026-10-24 the user reported completing a full original-game race without
problems in **Safari 26.2**, using **nfs3-perf-20261024T205132Z**. The user confirmed
that the first functional milestone was reached: selecting a car/course, racing
to completion and reaching the end of the acceptance flow with usable controls,
graphics, audio and simulation for that run.

**The complete race was driven and validated manually by the user.** Automation
only checked startup, menus, native input and short race/performance samples; it
did not complete a race. Compilation, Node runtime checks and loading a circuit
are supporting checks, not evidence of a completed race.

This validation applies only to the user's tested configuration and build in
Safari 26.2 on the development machine. It does not validate other cars, tracks,
modes, browsers, devices, repeated races or every graphics/audio setting. The
completion statement does not identify the exact manually tested car, course or
lap count. The earlier automated Corvette/Hometown/two-lap samples must not be
substituted for that missing manual test metadata.

## Observed transient issue

The user reports that activating **RACE** unexpectedly returned to selection
once. The behavior disappeared after reloading. Its cause is **not demonstrated**;
there is no basis to attribute it to caching, a particular resource error or a
specific engine path. Preserve this as an observation, not a diagnosed or fixed
bug. Reproduction should capture the build ID, selected car/course/mode, input
sequence, first error, phase changes and a downloaded log before reloading.

## Remaining limits

- At the historical race checkpoints, saves/settings were MEMFS-only. The later
  [storage build](local-storage.md) adds a bounded persistent whitelist; the
  user-confirmed name/Audio reload validation is recorded above. Other paths
  remain temporary or require separate coverage.
- Original resources and the prepared asset bundle are local-only and excluded
  from Git. No original executable, archive, patch or generated JS/WASM/data
  artifact is part of this port change.
- The subsequent [manual log analysis](manual-log-analysis.md) classifies the
  observed file probes and explains the manual phase labels. Wider menu-path
  applicability remains open; a successful race does not make every failed open
  safe.
- Broader compatibility, long-session stability, mathematical physics precision
  and other race configurations remain outside the evidence of this one test.
- Multiplayer and automatic race completion are out of scope. The original
  milestone predates the separate Modern validation documented above.

The development URL is always **http://127.0.0.1:8001/nfs3hp.html**. See
[web-port.md](web-port.md) for build/test instructions and
[performance-diagnostics.md](performance-diagnostics.md) for the historical
measurements leading to this build. Build IDs identify artifacts, not a promise
that a newly rebuilt binary has received the same manual validation.

## Isolated Glide3 context gate (technical execution, not user game validation)

Build **nfs-glide3-context-20261029T234606Z** created an actual WebGL2 context
in Safari 26.2 on a separate preview route. Real THRASH DllMain, availability
check, initialization and setvideomode ran; opening allocated a 640x480 target
and then stopped explicitly at grTexCombine. Separate synthetic framebuffer
tests verified color/depth readback, repeated opening/closing and partial-object
cleanup. Neither the game nor menu input, a race, audible quality or graphical
parity was tested. See [contract, evidence and reproduction](modern-glide3-context-preview.md).
The user-tested clamp build and main URL remain unchanged; no further clamp
validation is requested.

## Isolated translated textured pattern (technical execution only)

Build **nfs-glide3-draw-20261030T002320Z** was exercised in Safari 26.2 through
the separate probe. Real THRASH allocation, upload, texture binding and triangle
calls produced 29 passing GPU readback samples for the bounded RGB565/Z-buffer
subset, including perspective texture coordinates, affine vertex color, blending,
depth, clipping, replacement/reuse and rejected transfers. Context/state fixture
setup is explicit: normal THRASH_setvideomode still stops at its requested
Dither4x4 state. No game frame, race, audible quality or Windows visual parity is
validated. See [contracts and evidence](modern-glide3-textured-probe.md). The
functional clamp build, main artifacts, resources and saves remain unchanged.

## Normal Glide3 initialization (technical Safari probe only)

Build **nfs-glide3-normal-20261030T005601Z** was exercised in Safari 26.2 without
launching the game. Real THRASH_setvideomode returned 1 across three normal
openings, including video-only close/reopen and full restore/reinitialization.
The pattern after normal initialization passed 40 GPU samples, retaining the
previous 29 expectations, plus native pageflip front/default-framebuffer reads.
The old fixture passed its 29 samples separately. Dither state, W/Z semantics,
24-bit depth storage and neutral gamma are detailed in the
[normal initialization report](modern-glide3-normal-initialization.md). This is
not a user gameplay test, a game frame, audible evaluation, compositor/monitor
validation or Windows visual parity. The main clamp build and saves are unchanged.

## Modern Glide3 ARGB1555 (technical probe only)

Build **nfs-glide3-argb1555-20261030T012300Z** passed four isolated Safari 26.2
scenarios without launching the game. After normal THRASH initialization, 29 new
ARGB1555-suite samples (including return to RGB565) pass through talloc, tupdate, settexture, triangle drawing and
pageflip, checking both front and opaque canvas buffers. The 40 prior normal
samples and the separate historical 29-sample RGB565 fixture still pass. Tests
distinguish alpha-test discard from blending and depth writes. See the
[ARGB1555 report](modern-glide3-argb1555.md) for limits and the separate historical
1.05 / candidate 2.10 Windows references. No user gameplay, Windows visual parity
or additional clamp validation is attributed to this technical run. Main
artifacts/resources/preferences/saves remain unchanged.

## Integrated Modern Glide3 startup (technical Safari test)

Latest technical run: **nfs3-glide3-game-preview-20261030T230350Z**, Safari 26.2.
Single-level ARGB4444 passes42 real THRASH/GPU samples and the game reaches
recognizable **Game Setup** after the introduction finishes naturally. Only
Start game was clicked, with one final screen capture. The screen has visible
overlay/trailing artifacts; no menu option, keyboard input, controls, race,
audible quality or Windows visual parity is validated. No explicit missing
contract/fatal exception was observed in that window. See the
[ARGB4444 report](modern-glide3-argb4444.md). Main artifacts and user saves stay intact.

Image follow-up, Safari 26.2: the unchanged input-fixed build
**nfs3-glide3-game-preview-20261030T111308Z** displays Dolby Surround at eight
seconds with Start game only. A bounded snapshot at15 seconds had not
established a persistent black screen. Diagnostic build
**nfs3-glide3-game-preview-20261030T120218Z** follows real MAD decode → guest
RGB565 → native THRASH locks → GPU → canvas. Full automatic movie completion
is observed, followed by rejected menu uploads and a fatal texture-source
boundary. No menus, options, input controls, audio quality or race is validated.
See the [image report](modern-glide3-startup-image.md).

Latest technical run: **nfs3-glide3-game-preview-20261030T111308Z** in Safari 26.2.
DirectInput now publishes a valid interface/vtable after independent COM pool
initialization. The prior434f20/4350a0 overflow is absent during15 observed
seconds. The automatically reached canvas is black; no menu, textured game
frame, controls, audible quality or race is validated. One Start click and one
screen capture only, with no interaction inside the game. The shared correction
has isolated native-flow tests and the prior GPU/thread/TLS/LFB regressions;
see the [input initialization report](modern-glide3-input-initialization.md).

Follow-up build **nfs3-glide3-game-preview-20261030T105701Z** accepts FogMode2
and the game's subsequent Off transition. Startup stops at a separate
sub_434f20/sub_4350a0 recursion before textured game drawing. One Start game
click only; no game navigation or user gameplay validation. The isolated
**nfs-glide3-fog-probe-20261030T105726Z** passes 15 CPU-oracle/GPU comparisons,
including actual THRASH calls, plus the previous format/LFB/lifecycle checks.
Custom density levels are not applied by this experimental backend. Main
artifacts and persistent user data are unchanged. See the
[fog report](modern-glide3-fog.md) for the exact contract and limitations.

Historical first-preview result:

Build **nfs3-glide3-game-preview-20261030T103001Z** runs real NFS startup in an
isolated temporary MEMFS session. Safari 26.2 reached normal 640x480 mode setup,
shared SDL-context use by two serial guest threads, front/back LFB read/write
probes and two clear-buffer presentations, then stopped explicitly at
**grFogMode(2)**. No textured game frame, introduction/menu, controls, race,
audible quality or Windows visual parity is validated. Only Start game was
clicked; no menus or races were automated. User persistent data and the main
clamp build are untouched. See the [startup report](modern-glide3-game-preview.md)
for exact scope, technical regressions and the next missing contract.

### Experimental Glide3 diagnostics and lines (2026-10-30; technical observation)

Build `nfs3-glide3-game-preview-20261030T234515Z` remains a separate temporary
MEMFS preview. Authorized Safari 26.2 automation used Start game only, waited
for the intro naturally and reached Game Setup. The menu still shows repeated
logo/overlay artifacts. The same build with aggregate diagnostics published
about 3 frames/s versus 2.2–2.4 with explicit verbose diagnostics in short idle
menu windows. This is not race, interaction, audio or Windows parity validation.
Hidden-document runs were excluded from that comparison. No menus were operated
and no races were started automatically.

Nineteen GPU line samples traverse the actual THRASH DLL; RGB565/ARGB1555/
ARGB4444, fog, LFB, depth, TLS and lifecycle regressions pass. The user's actual
menu action that formerly reached `_grDrawLine@8` still needs manual repetition.
See [Diagnostics and lines](modern-glide3-diagnostics-and-lines.md) for measured
costs, explicit support limits, artifacts and the single manual follow-up.

The delivered successor `nfs3-glide3-game-preview-20261030T235819Z` only adds
error-safe diagnostic snapshot/download handling to the same graphics sources.
A fresh 120-second visible Safari Start-only run again reached menu resource and
textured-draw activity without fatal records; its last measured publication rate
was 2.6/s. No additional screenshot, menu input, race or audible test was performed.

### Experimental Glide3 uniform cache (2026-10-30 local; technical tests only)

The delivered preview is `nfs3-glide3-game-preview-20261031T001435Z`. Authorized
Safari 26.2 checks used Start and one normal Escape during confirmed movie
playback, then no menu input. Six stable five-second menu windows measured
2.90 presentations/s on the previous build, 8.20 with cached locations and
per-primitive error checks, and 12.30 with cached locations and boundary checks.
A separate visible repeat measured 12.4/s and took one final screenshot; menu
logo overlays are still present. This is no user interaction, race, audible
quality or Windows parity validation. No changes to game timing or quality
were made. All sessions used temporary MEMFS, not the user's persistent saves.

Seventy-two Python tests and the prior GPU samples pass. New actual-DLL GPU
checks verify cache lifetime/reopen and an expected fatal GL-error checkpoint
before pageflip; detailed and default error policies both pass the pixel tests.
See [Uniform cache](modern-glide3-uniform-cache.md) for exact scope and evidence.


## Experimental TMU, menu clear and dispatch follow-up

Preview **nfs3-glide3-game-preview-20261031T012513Z** has technical native-DLL GPU
coverage of reset/reallocation at0x78800 and ARGB1555 replacement, with prior
submitted pixels retained. The supplied user log establishes the first invalid
overlap rejection before grTexSource; its exact interactive sequence has not
been repeated automatically. A single manual retry through that menu remains
necessary. No race or audible claim is made.

Authorized Safari26.2 Start + intro skip, then no menu input, measured the same
build640x480 automatic menu for30s in each policy: per-call12.33/s versus safe
reuse24.03/s. Separate one-shot probes verify a full reused-back clear and exact
front-to-default RGB copy before swap/commit. Logo overlays are still open;
performance and publication checks do not demonstrate their correction or
Windows visual parity. Main functional route/resources/user saves are intact.
See [TMU/dispatch/menu evidence](modern-glide3-tmu-dispatch-and-menu.md).


## Glide3 manual race phase clarification and bridge follow-up

The user confirms starting a race in **nfs3-glide3-game-preview-20261031T012513Z**.
Its terminal windows (about10–12 publication requests/s) are racing. The final
complete window has56 requests/5s,2,186,491 C GL entries and61,290 context
acquisitions; it must not be compared directly with the separate24.03/s automatic
menu. No complete race or disappearance of overlays is confirmed by this log.

New preview **nfs3-glide3-game-preview-20261031T021540Z** uses VM-held leases and
explicit host-renderer ordering. Technical CPU/GPU/thread checks pass. Equivalent
automatic-menu A/B on the same runtime measures26.53 to64.00 requests/s; this is
neither verified compositor FPS nor race validation. The final handoff adds graphics-mutex elapsed timing and launcher wording to the
measured020101Z implementation. The final export-scoped control reaches the menu;
the default-policy repetition is blocked by WebDriver before Start and excluded.
The final default/race execution remains pending the user; HTTP is not validation.

One post-measurement capture still shows logo overlays. Clear/front-copy proofs
remain scoped to their observed frame. mprotect warnings are counted with the
first message retained; SDK returns and Win32 VirtualProtect failures are unchanged.
A brief matching race and downloaded log are needed, without markers or completion.
See [race submission evidence](modern-glide3-race-submission.md).

## Race speed and separate raster symptoms (October31)

The user's race in **nfs3-glide3-game-preview-20261031T021540Z** supersedes the
previous pending-execution note for that build: fluidity improves substantially,
but the user feels accelerated simulation. The supplied screenshot shows four
separate open symptoms: black sky band, light vegetation/cable borders,
rectangular shadows/transparency and an apparently transparent mirror car.
Neither normal simulation speed nor correction of these defects is established.

New isolated preview **nfs3-glide3-game-preview-20261031T122846Z** adds passive
64-tick/s world/HUD observation against a direct monotonic clock, automatic phase
exclusions and a fresh final Download log publication. Native THRASH quad GPU
patterns pass; they do not validate those race scenes. The shared context
improvement is retained. No race/menu navigation was automated; no pacing,
physics, visibility or quality change was made. Main URL and real saves are intact.

One user test remains: start a race, wait for GO, drive about45–60 real seconds
without pausing or switching tabs, then download while still racing. No marker,
console, manual stopwatch or complete race is requested. See
[race clock and raster report](modern-glide3-race-clock-and-raster.md).

## Manual race timing evidence for122846Z

The user supplied the log of the requested manual race in
**nfs3-glide3-game-preview-20261031T122846Z**. The final observer publication is
fresh:78.34330005 valid real seconds,78.34375 simulation seconds, ratio1.000005743;
the HUD sample ratio is1.000164527. World updates and presentation requests are
separately5014. This supports normal average world-clock speed in those valid
intervals, with temporary deficit/surplus in two short windows. It does not
certify all physics/animations, a completed race, sound or graphical fidelity.
The four graphical defects remain open. New isolated GPU replay of three
recorded sky/background triangles passes, without running another game session.
See [manual log review](modern-glide3-race-log-review.md). No further timing run
or manual markers are requested for this evidence review.

## Pending one-frame sky-band evidence

Isolated preview **nfs3-glide3-game-preview-20261031T162939Z** adds the optional
**Capture sky frame** control. During a manually started race with the band
visible, click it once, wait for completion and use Download log. No new timing
drive or complete race is requested. The band and the other three visual
symptoms remain unresolved; synthetic capture tests and real-THRASH packet GPU
regressions do not replace this manual evidence. See
[capture procedure and limits](modern-glide3-sky-frame-capture.md).

The user supplied the162939Z log and screenshot. The band is visible, but the
detector selected no points and recorded no draw interval. Transparent PNG
export had lost hidden RGB; the old `complete:true` is not a complete frame.
No engine correction is claimed. New isolated164332Z fixes the diagnostic and
requires only one band capture plus Download log. See
[manual capture findings](modern-glide3-sky-capture-log-review.md).

The user's164332Z capture contains a complete native publication interval and
identifies sky RGB120,182,239 with alpha0 surviving both copies into an
alpha:true canvas. A standalone Safari compositor test reproduces the black
region and verifies opaque presentation as the correction. Preview165638Z
requests/verifies alpha:false for the shared SDL context. No automated race was
performed; disappearance of the band in the real race remains pending a short
manual check. The other three visual symptoms remain open. See
[opaque presentation evidence](modern-glide3-opaque-presentation.md).

The user subsequently confirms that the sky band is gone in165638Z, with
alpha:false reported by the log. This validation is limited to the sky defect
in the tested scene. The supplied final observer ratio0.9986803469 is within
the recorded±0.003113615371 endpoint tolerance: no accelerated simulation clock
is demonstrated in19.83868018 valid real seconds. This does not validate all
physics/animations or the other visual defects. See the independent arithmetic
in [opaque presentation evidence](modern-glide3-opaque-presentation.md).

The user supplied the subsequent stationary starting-scene image (HUD0:04.54,
0KPH). Sky is continuous and the earlier obvious bright shadow rectangle is
not apparent in this image; no general fix is inferred. A checker-like region
in the mirror ground is visible, with no nearby mirror car to assess. Its cause
is unproven. New isolated182931Z offers a single opt-in mirror-frame trace from
actual GL clip discovery; real race evidence is pending. Its Start-only check
confirms opaque context and no capture before racing. See
[targeted mirror capture](modern-glide3-mirror-frame-capture.md).

## High-quality race deficit in212323Z

The user confirms improved perceived fluidity in212323Z. Its supplied log
measures104.3978196 valid real seconds versus86.484375 world/current-lap seconds,
ratio0.8284116981, with5,535 updates and presentation requests. Configuration:
640×480, Car/Rear View/Horizon/Effects High, View Distance Medium. This does
**not** validate normal simulation speed; earlier near-one samples apply only
to their own settings/intervals. No automatic race or physics validation.

Isolated221253Z preserves timing and batching, reduces measured redundant
bridge work and records native recovery stages. Technical tests and automatic
startup/instrumentation checks pass; the High-race effect remains unvalidated.
One same-configuration manual45–60-second drive after GO and Download log
while still racing is pending. See [Clock deficit](modern-glide3-clock-deficit.md).

## Manual High-quality follow-up in221253Z

The user supplied the complete221253Z log and reports a very positive result.
At640×480, High detail and View Distance Medium,62.02322021 valid real seconds
contain62.015625 simulation/current-lap seconds, ratio0.9998775424. The HUD ratio
is1.000267177; both satisfy their recorded endpoint bounds. Scheduler stages
are coherent, with no missed-hook mismatch, native deadline reset or input resync.
One transient slow window and compensating recovery remain. No new fatal error
is recorded; existing missing-file diagnostics remain. This supports normal
average simulation-clock speed only in the valid sampled intervals, not a
completed race, every physical/animation path, audible quality, visible64FPS
or closure of transparency/cable/shadow/halo defects. Keep the optimizations as
the next preview's baseline. See
[complete review and proposed matched Glide2 test](modern-glide3-high-quality-validation.md).

## Pending Modern Glide3720 selection and race measurement

Build **nfs3-glide3-game-preview-20261101T015835Z** exposes1280×720 through the
real driver's packed-mode protocol, retaining640/800/856. Native menu-fragment
and actual-DLL/GPU tests pass; they are not manual menu input or racing. The
agent observed automatic startup/menu only. The user will check720 Done/reopen,
cancel, a45–60-second High/View Distance Medium race with an in-race log, then
fullscreen and return to640.221253Z normal average clock speed is not generalized
to720p; transient-delay reporting remains. No new visual-defect, audible or
complete-race acceptance is claimed. See [procedure and limits](modern-glide3-720.md).

## Pause navigation in the five-level Glide3 preview

The user reproduced near-total pause navigation blockage in
**nfs3-glide3-five-fog-preview-20261102T152640Z**. Paused windows show VM waits
up to 8.595 seconds, almost continuous VM occupancy, 0–2 timer dispatches and
about 900 Finish/presentation requests per five seconds. Stopped world updates
are normal pause behavior; these counters do not measure key latency.

**nfs3-glide3-pause-admission-preview-20261102T160549Z** corrects demonstrated
VM admission barging using an experimental FIFO gate. Technical SDL input,
thread/TLS/graphics-retirement and actual-THRASH GPU regressions pass. A matched
full RGBA pattern is byte-identical to the previous policy. Only startup/intro
was executed automatically, with an isolated storage test namespace. The user
still needs to verify pause Up/Down, submenu/return, resume, a repeated cycle,
and active-race clock speed. No manual success is claimed yet. See
[mechanism, evidence and procedure](modern-glide3-pause-admission.md).
