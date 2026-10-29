# Manual browser race validation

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
