# Race clock observation and separate raster defects

Current preview: **nfs3-glide3-game-preview-20261031T122846Z**.

**Manual evidence update:** the user has now supplied the race log for this
build. Its fresh final snapshot measures78.34330005 valid real seconds versus
78.34375 game seconds, ratio1.000005743; no sustained clock acceleration is
demonstrated in those intervals. See the [log review and recorded GPU replay](modern-glide3-race-log-review.md)
for short-window variation, physics limits and the four still-open raster symptoms.
This supersedes the pending-manual-execution statements below; it does not
establish a completed race, audible quality or graphical parity.

URL: http://127.0.0.1:8001/glide3-game-preview/nfs3-glide3-game-preview-20261031T122846Z/nfs3hp.html

The main route remains **nfs3-modern-texture-clamp-20261029T025113Z**. This
preview retains temporary MEMFS only, the existing render epoch/context gate,
and the existing application resolution. It neither restores nor writes real
IndexedDB saves. No simulation pacing, physics, timers, draw distance, texture
quality, graphical effect, or framebuffer precision was changed.

## Evidence received

The user ran a race in **nfs3-glide3-game-preview-20261031T021540Z** and reports
much better fluidity, but a feeling of accelerated simulation. No completed race
or correct simulation rate is claimed for this preview. Its 467-line log is
readable locally. The supplied screenshot was seen: a horizontal black sky
region, light vegetation/cable edges, rectangular bright transparent/shadow
regions, and an apparently transparent car in the mirror are separate symptoms.

The last complete five-second window (02:39:02.782 UTC) has 320 presentation
requests, 2,054,996 instrumented GL entries, 960 acquisitions/releases,
36,150 state applications and 427,342 state reuses. Lease wall time is92.976ms,
dispatch2021ms and draw963.337ms. These nested timers must not be added. There
are no repeated uniform-location queries. The last download snapshot is only
about2.145s (137 requests,411 acquisitions), not another five-second window.
These observations retain the demonstrated bridge improvement; 64 publication
requests/s does not establish unique visible FPS or simulation speed. They are
user-race evidence, not a comparison against the separate automatic menu.

## Native clocks and units

All native addresses below refer to the pinned Modern executable SHA-256
`240a083a78ac3b836f0bdf3fe643a1c6568c12eefa5a186a2f6edd808596dca6`.
The adapter changes copied translation sources reproducibly; no generated C++
was edited by hand and the original input remains intact.

| Measurement | Native consumer and meaning |
| --- | --- |
| World clock | `[0x7d3684]`, incremented at4c4a9c once per `sub_4c48d0` world update. Init resets it; the countdown GO branch sets `[0x7d3680]=1` at4c491c after512 ticks. |
| Units | Formatter489750 divides its input by64, divides seconds by60 and computes hundredths from the remainder multiplied by100/64. English format is `%d:%02d.%02d`. Therefore64 ticks are one displayed game second, not64 milliseconds or64 presentations. |
| Current lap elapsed | Native483113–483128 computes `[0x7d3684]-[HUD car+0x238]`. The car's lap index is at+0x234. The observer uses that actual HUD car, not a guessed global player index. |
| Displayed HUD time | At48326f–48327a the game passes `[0x72522c]` to4898b0, then489750. The native branch at4830a7–4830b7 can select a stored completed-lap value instead; it is deliberately held temporarily. This is observed separately and not subtracted across laps. |
| Input sequence | `[0x79c4ac]` and consumed `[0x7d3688]` belong to input/control processing. They are not substituted for the world clock. |
| Timer requests | Native4b5cca requests128Hz from48eff0. It computes fixed-point milliseconds per callback `(1000<<16)/frequency` at79c170. Native48ed30 accumulates fractions and rearms a one-shot `timeSetEvent` using `timeGetTime` deadlines. Native42dc60 subdivides timer notifications;128Hz is not the simulation-update rate. |
| Guest host-time APIs | `GetTickCount` and `timeGetTime` use low32 bits of SDL_GetTicks in milliseconds. Their overflow/conversion is not used as the observer's reference. `timeBeginPeriod` does not promise browser timer precision. |
| Scheduler | Existing `src/lib/timer.cpp` uses steady_clock deadlines on a dedicated pthread. Callbacks enter the serialized guest VM and may be late. This increment does not change scheduling or catch-up behavior. |

The reference is direct worker `emscripten_get_now()` monotonic milliseconds,
bypassing guest API offsets, integer truncation/wrap and rearming arithmetic.
It can share the underlying browser clock with SDL; it does not use guest
elapsed values to measure real time. No new proxy, wait, sleep or rate limit is
added per update. The small observer runs under the existing VM serialization. The HUD consumer
copies its already-read car/lap fields; update samples use those copies. They
do not add a locking MemMap range lookup or dereference an old car pointer.

## Phase detection, exclusions and export

A preview-only RAII scope encloses the actual4c4e40 race loop. The update sample
is immediately after native4c4a9c. The adapter also observes all13 direct
stores to7d36a0/7d36a8 in this native flow, so even a pause entirely between
presentations is excluded at its entry/exit, not inferred from a long gap. Successful grBufferSwap samples separately
count presentation requests; they are not world updates or unique visible
frames. Another adapter observes the actual HUD clock consumer without changing
CPU registers, flags, memory, stack or return paths.

The observer accepts intervals only while inside that loop, GO is set,
7d36a0/7d36a8 are clear, exit7d369c is clear, the HUD car is identified, the
native mode is0 or1, and the document is visible. Other modes are explicitly
excluded, not silently classified as normal racing. Browser visibility,
pagehide/pageshow and freeze/resume advance an atomic visibility generation.
Gaps longer than2s are conservatively excluded as possible suspension. Such
exclusions are counted; this policy must not be mistaken for proof of normal
speed during a stall/catch-up period.

Counter rollback/wrap, a new race-loop session, car/lap change or lap-clock
rollback excludes the crossing interval. Any excluded interval restarts the
current valid window; lifetime totals retain prior valid segments. Load,
countdown, pause, finishing and menu intervals have separate reason counts.
The HUD observer measures only values equal to the native current-lap elapsed
expression; held completed-lap displays are excluded. Its totals are a separate
view of the same game time, not a second independent simulation oscillator.

Every approximately5 real seconds the worker publishes a bounded snapshot.
`[race-clock]` exports window and lifetime valid real seconds, simulation and
lap seconds, ratios, actual world-update counts, presentation-request counts,
excluded time/reasons, resets/lap changes and largest valid sampling gap. The
HUD totals are exported independently as `displayedHUDWindow/Total`. Ratios
remain null for less than5 valid seconds. The endpoint uncertainty estimate is
`(2/64 + 2*largestSamplingGapSeconds)/validSeconds`; it uses observed sampling
gaps, never a presumed60Hz rate or a rate inferred from presentation requests.
Use long valid windows and the recorded bound before classifying a deviation.
A ratio near1 does not itself certify physics integration or perceived handling.

Download log requests a fresh publication asynchronously. The worker services
it on its next normal observer sample; no VM lock is acquired by the launcher.
All shared snapshot bytes are atomic, with a bounded version check; readers do
not spin or block audio/rendering. The final record states `fresh=true/false`.
If there is no response within1.5s, the existing snapshot/log is still available
and explicitly stale. No manual markers, console actions or stopwatch are needed.
Runtime identification and racing ratios remain pending the user's race.

## Raster findings: no speculative correction

Native THRASH_drawquad60003480 copies XY, packedARGB and Q, scales Z by65536
and ST by256*Q, then emits triangles `(0,1,2)` and `(2,3,0)`. The real native
quad is now used by all42 ARGB4444 GPU acceptance samples. The independent
five-sample raster probe additionally checks variable-Q texture projection,
screen-affine color and alpha, and far/sentinel W depth under both LESS and
LEQUAL. Both front storage and presented-canvas pixels are read.

| Symptom | Established evidence | Still needed |
| --- | --- | --- |
| Black sky band | Synthetic native quads pass variable-Q/layout tests. Far sentinel Q65536 has historical wrapper depth65535/65536. With clear at that depth, LESS rejects and LEQUAL accepts, as the GPU probe verifies. The ordinary nGlide1.05 clear branch also multiplies the requested depth by2^-16. This is not evidence that the real sky uses either comparison. | Real sky command bounds, Q, cull, depth comparison/write, source and blend state. No stronger clear, special sky depth or background color was added. |
| Light vegetation/cable edges | Existing RGB565/ARGB1555/ARGB4444 decoding and separate alpha-test/blend paths pass. Static historical1.05 conversion preserves RGB in alpha-zero1555/4444 texels. That RGB must not be erased just to hide a border. Existing19 line tests remain applicable. | Actual material/filter/address/alpha reference and vertex alpha. A filtered cutout, line raster edge and incorrect alpha state are different hypotheses. |
| Rectangular shadows/effects | Native quad texture, alpha, blending, Z-mask/discard and state-transition samples pass. This does not validate the game's shadow commands. | Actual source format/alpha range, color/alpha combines, blend, clip and depth state. No forced discard/clear or opacity override. |
| Apparently transparent mirror car | Front-copy and controlled buffer-clear proofs concern only their tested frames. The screenshot alone cannot identify texture, vertex alpha or ordering as the cause. | Actual mirror-pass state and emitted alpha. Not declared fixed by better submission performance. |

Historical reference checks use supplied nGlide1.05 read-only; current2.10
remains a separate candidate, not an invented behavior. No nGlide/D3D9 code was
translated or executed. These are contract tests, not Windows visual parity.

The preview captures at most24 CPU command witnesses automatically during the
first128 world ticks of identified active racing: up to8 upper-wide triangles
and16 alpha-pass state/source cases. They include native draw entry, bounds,
clip, source/TMU format and uploaded alpha range, input vertices/Q/ST/color,
modeled depth, culling verdict, test/blend/combiner/filter/address/fog states.
They answer the specific sky-depth and alpha-state questions above. They are
not GPU readbacks or proof of what the scene finally displayed. The observer
never substitutes vertices or changes those states. No per-triangle stream,
per-primitive glGetError/readPixels or new synchronization was introduced.

## Technical validation and manual handoff

- Native CPU observer tests cover normal, double and half speed, countdown/menu/
  load/pause/hidden/finish exclusions, visibility generations, suspension,
  rollback/wrap, lap/reset and window restart. Native instruction pins verify
  the clock unit/formatter and actual HUD consumer against the executable hash.
-76 Python/native tests pass, including existing translator/CPU contracts.
- Node loader/lifecycle/catalog tests and launcher temporary-storage tests pass;
  launcher doubles test visibility/freeze and fresh final download. These do
  not run a race or establish browser timing.
- Actual SDL/guest-thread/TLS/FS+4, COM initialization, Modern API, memory and
  configuration probes pass outside the browser.
- Safari26.2 GPU probes pass normal init/open/close,40 normal RGB565 samples,
  29ARGB1555,42ARGB4444 using native quad,19lines,15fog, LFB/depth, source reuse,
  serialized state, dispatch scopes, query cache and intentional-error boundary.
  Five additional quad samples pass: red perspective texture; approximately
  (127,0,128,255) affine color; (255,0,0,128) affine alpha; blue LEQUAL sentinel;
  black rejected LESS sentinel. Expected color/alpha values have2/255 tolerance.
- GPU build: `nfs-glide3-raster-regression-20261031T121437Z`. This is a separate
  synthetic harness, not game execution or racing validation.
- Earlier preview120604Z reaches the automatic menu after authorized Start and
  intro Escape, with no menu navigation.15.001s contains960 publication requests
  (63.996/s), zero valid race time and `outside race` exclusions. It validates
  phase exclusion in that observed workload, not racing speed or visual quality.
  The intermediate121848Z adds the sampling-gap uncertainty bound and bounded witness
  lifetime. Its separate Safari26.2 startup repetition also reaches the automatic
  menu:960 publication requests/15s,640x480, no persistent mount, no fatal error.
  All seven exported clock samples report `outside race`, zero valid race time
  and null speed ratios. No raster witnesses are emitted in the menu, as intended.
  These are request counts and phase checks, not a new race benchmark. The
  current122846Z additionally observes native pause transitions even without
  drawing, and retains the latest coherent non-blocking snapshot during publication.
  Its final execution attempts stopped **before Start**: Safari reports
  `Ready — temporary session`, `ready=true`, `storage=false`, `focus=false`,
  `visibility=hidden`. Coherence and scratch WebGL verification completed, but
  the foreground-only test correctly refused to run. This is neither a game
  crash nor validated game startup. The fresh worker-publication check was not
  reached in that final build; launcher doubles pass, real racing export awaits
  the user's foreground test. No further menu or race interaction was attempted.

The final HTTP check verifies all5 preview artifacts and their285 recorded
source/header hashes, plus all4 unchanged main artifacts on port8001. This is
artifact provenance, not execution validation. Raw technical evidence remains
ignored under `local/glide3-feasibility/`.

## Source changes in this increment

- `scripts/prepare-glide3-game-preview.py`: reproducible preview-only native
  race/HUD anchors; separate generated overlayv9, original/v7/v8 preserved.
- `experiments/modern-glide3/race_clock.h`, `race_clock_bridge.h`,
  `race_clock_observer.h`: passive model, native adapters, bounded publication
  and targeted CPU state witnesses.
- `game_preview.cpp`, `game_preview.html`: observer inclusion, visibility,
  five-second export and asynchronous fresh final download; no persistent mount.
- `runtime_api.h`, `native_draw_scopes.h`, `draw_api_impl.h`, `draw_pipeline.h`:
  preview-only observation hooks and upload alpha metadata. Drawing equations,
  ordering, culling, clear, depth and blend contracts remain unchanged.
- `argb4444_probe.h`, `raster_contract_probe.h`, `draw_probe.h`,
  `loader_harness.cpp`, `scripts/check-modern-glide3-preview.py`: actual native
  quad coverage and five independent GPU expectations.
- `scripts/measure-glide3-menu.py`: optional fresh observer-export check after
  the measurement and explicit readiness/visibility failure details; no new
  game interaction or screenshot requirement.
- `tests/glide3_race_clock.cpp`, `tests/test_modern_glide3.py`,
  `tests/glide3_temporary_launcher.cjs`: model speeds/exclusions, pinned native
  consumers, browser lifecycle doubles and final download.
- This report and links/validation updates in `modern-active-development.md`,
  `manual-validation.md` and `modern-glide3-race-submission.md`.

The new build's manifest fingerprints the actual compiled sources/headers,
game/driver generation manifests and HTML/JS/WASM/data/symbol artifacts. Staging
checks source/object/header/link times and refuses to overwrite an existing
preview; it checks the functional build before and after. All pending work is
preserved and no commit or push was made.

Manual test (one reproduction, no complete race): open the current preview,
start a race, wait for GO, drive about45–60 real seconds without pausing or
switching tabs, and use Download log while still racing. The log suffices for
the next timing assessment and the bounded raster-state evidence. No additional
screenshots are requested now. Preserve the user's four separate visual symptom
reports until their causes are demonstrated.
