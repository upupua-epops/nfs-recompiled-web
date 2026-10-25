# Browser performance audit — 2026-10-24

Historical base-port record. Modern is now the sole active target; use
[the active Modern guide](modern-active-development.md) for current build,
preparation, serving and validation instructions.

Current checkpoint: the user later completed one full race manually in Safari 26.2
with `nfs3-perf-20261024T205132Z`. The historical measurements and pending-test
statements below describe the earlier automated investigations, not a completed
automatic race. See [manual-validation.md](manual-validation.md) for validation
scope and the unexplained transient RACE return.

The acceptance target remains a completed original-game race with correct elapsed
simulation time, usable controls, stable presentation and audible sound. Neither
compilation nor the startup measurements below validate that target.

## Actual starting configuration

The manually tested `nfs3-20261024T185421Z` was **Debug**, not Release. Its saved
`build.ninja` and manifest are in `local/web-performance/original-debug-*`.

| Item | Original debug build | Performance profile |
| --- | --- | --- |
| C++ | `-O1 -g3 -fno-inline-functions` | `-O3 -g2`, normal inlining |
| Link | No explicit optimization level; `-g3` | Explicit `-O3 -g2` |
| Emscripten assertions | 2 | 1 |
| Stack checks | 2 | SDK default with assertions (cookie check) |
| GL assertions | 1 | SDK default, no per-call GL assertion instrumentation |
| Project `NFS2_ASSERT` | Active | Active, including fatal traps |
| MMX / FPU | MMX on, pedantic FPU off | Same; no fast-math flag |
| Main / graphics | pthread, `OFFSCREEN_FRAMEBUFFER`, main-thread WebGL proxy | Same |

Release `-DNDEBUG` does **not** remove the project's `NFS2_ASSERT` macro. Fatal
MessageBox reporting, SDL/context/commit return checks, shader checks and original
game termination remain. Unexpected errors are not filtered. Debug remains in
`build/web-debug`; an instrumented reference is in `build/web-profile-debug`.
Performance output is in `build/web-perf`, the new default build/server directory.
The manifest records actual representative compile commands and Ninja link flags.
Current served performance ID: **nfs3-perf-20261024T205132Z**. The full Debug reference
used during the performance audit was **nfs3-debug-20261024T203634Z**; later
Debug rebuilds receive their own IDs.

```
NFS_WEB_MODE=perf bash scripts/build-web.sh
NFS_WEB_MODE=debug bash scripts/build-web.sh
NFS_WEB_MODE=profile-debug bash scripts/build-web.sh
python3 scripts/serve-web.py
```

Only **http://127.0.0.1:8001/nfs3hp.html** is used. The server checks artifact hashes
and build identities before listening. Restart only the verified project server
after building. `NFS_WEB_DEBUG=1` still selects the full debug profile.

## First demonstrated bottleneck and isolated comparison

Real Safari 26.2, one automation session at a time, fresh MEMFS per navigation,
Start via the explicit diagnostic DOM click, then 90 seconds with no menu input.
No compilations ran during measurement. The two runs below use the **same**
instrumented Debug build `nfs3-profile-debug-20261024T202159Z`; only the `logView`
query differs. Both runs' game samples were visible. This isolates the log view
change from compiler optimization, physics, timers and renderer changes.

The previous logger reconstructed the last 1,500 lines of a textarea and read
`scrollHeight` for **every message**. Reading it forces browser layout. SDK
mprotect warnings from timer allocation alone generate hundreds of messages per
second. Main-thread WebGL, MEMFS syscalls and audio then compete with that work.

| Real observation | Per-message log UI | Batched log UI (4 Hz) |
| --- | ---: | ---: |
| Observation covered by samples | 90.21 s | 90.02 s |
| Log view wall time | 83.43 s (92.5%) | 4.65 s (5.2%) |
| View updates | 5,575 | 357 |
| Raw log messages retained | 5,575 | 45,596 |
| Frame submissions/s in active intro windows | 3.57 | 14.60 |
| Frame interval p50 / p95 bucket upper bounds | >128 / >128 ms | 68 / 68 ms |
| Presentation/commit wall time, mean | 51.99 ms | 0.203 ms |
| Legacy main-thread proxy wait, mean | 23.68 ms | 0.321 ms |
| VM entry wait, maximum | 1,719 ms | 55.4 ms |
| Timer deadline to VM entry, maximum | 1,718 ms | 57.4 ms |
| Timer callback interval, mean | 18.59 ms | 7.83 ms |
| File read wall time, mean | 13.81 ms | 0.102 ms |
| File bytes read | 4,694,916 | 15,336,324 |
| Audio source bytes unavailable | 952,196 | 0 |

“Active intro windows” means five-second reporting windows with at least ten
software frame submissions; cold-loading windows are excluded from that FPS
calculation. Full-run distributions retain loading gaps. The first run has a
36.7-second gap between frame submissions; the batched run's maximum is 1.30 s.
The same startup without input advances further within 90 seconds after the fix,
so total read volume and draw counts differ. These are submission rates, not a
measurement of the display's scanout or GPU execution.

The isolated correction changes **only the diagnostic view refresh**. Messages
are still collected as they arrive and Download log includes them. Original
simulation time, the 16 ms presentation delay, timer callbacks, MMX/FPU, precision,
physics and thread architecture are unchanged.

## What the measurements mean

- C++ records fixed-size atomic counters and 2 ms histograms, with an overflow
  bucket for >=128 ms plus exact maximum and aggregate mean. A JSON snapshot is
  emitted every five seconds; the C++ hot path allocates no telemetry storage
  per event and emits no per-frame messages. The JS method observers add timing
  and wrapper overhead; instrumentation is not claimed to be free. Snapshots
  across threads are approximate near reporting edges.
- `softwareFrame` and `glideFrame` measure logical submission intervals.
  `present` includes presentation setup and commit/proxy wall time, **excluding**
  `pacing` (the existing SDL delay). Software upload/conversion, Glide submission,
  texture upload, context operations and VM mutex waits/holds are separate scopes.
  These scopes overlap: **do not add them as an exclusive frame budget**.
- VM hold time includes translated game logic, decoding, render calls and some
  waits. It is **not an isolated simulation/physics measurement**. The race update
  function has not been mapped sufficiently to label a CPU slice “simulation”.
- SDK legacy main-thread queue calls/waits are observed with linker wrappers;
  wrappers forward all arguments/results and preserve queue semantics. Queue
  counts include SDL/context operations and omit newer proxy mechanisms. Application
  GL requests and native WebGL method calls are separate counters. The latter
  include the SDK's internal blit. They are not interchangeable draw-call counts.
- WebGL main-thread CPU time is observed around native methods, without changing
  arguments, return values or exceptions. No GPU timer query is used. The baseline
  had only 21 ms inside WebGL methods but 22.75 seconds in proxy waits across the
  full run. This supports main-thread queue starvation, not an expensive GPU draw,
  as the first bottleneck in this scenario.
- File bytes/durations cover the Win32 File read bridge, not every libc or mmap
  path. Game assets are already in MEMFS; these read waits are not disk latency.
- Timer lateness is observed both when the scheduler dequeues and when the
  original callback enters the VM. Callback frequency is measured, not forced.
  The original `sub_48ed30` adjusts its next delay to compensate time; event count
  alone is **not a simulation speed ratio**.
- Audio counts requested/fed/written bytes and unavailable bytes in active source
  buffers. A short source is filled with silence by the existing mixer; it is an
  indicator, not proof of a physical output-device underrun. Browser callback gaps
  and audio context state are also recorded. **AudioContext remained suspended
  under the initial DOM-start comparisons**. Later native input activated real
  playback and measured callback gaps, as recorded below. Audible continuity
  still requires manual testing; zero source shortages does not validate sound.

## Graphics route and duplicate work

The executable configures the original `voodoo2` driver / 3Dfx Voodoo2 registry
entries. In the measured introduction, counters show **DirectDraw software image
presentation**, 16-bit RGB565 uploads. The batched reference has 1,299 software
frame submissions, 1,299 image uploads, 1,301 presentations and two initialization
Glide swaps with **zero geometry**. Palette conversions are zero. No duplicated
software upload per frame was observed in that path.

`Renderer::swap` still has a branch that repeats upload/presentation twice for
30 Hz pacing. The measured intro instead uses front-buffer unlock, one upload
per frame. The repeat branch and 8-bit menu conversion must be checked with the
manual phase markers; neither is silently removed. Glide batches geometry into
one vertex buffer with state-dependent draws, then presents its framebuffer via
a fullscreen triangle and the SDK's canvas blit. These are distinct stages, not
proof that the scene is rendered twice. Texture conversions occur on texture
uploads and are counted. A later native-input session also measured Glide in an
actual race, as recorded below.

## Final low-cost diagnostics

The normal log view refreshes at most four times per second. Its preview is
bounded to 200 entries / approximately 32 KiB, with wrapping disabled. Histogram
JSON stays complete in the downloadable log; the preview shows a sample marker.
The exact, already
identified SDK warning `warning: unsupported syscall: __syscall_mprotect` is shown
once; subsequent occurrences are explicitly counted as `browser.mprotectWarnings`
in each report. C++ separately counts calls and failures, still calls mprotect,
checks its real return, logs failures and retains the fatal assertion. No syscall
failure is changed to success. Every other error/message remains complete.
`?logView=immediate` restores the per-message reference behavior for diagnosis.

The page shows its build ID and five-second submitted-FPS/WebGL/audio-state
summary. Mark phase labels subsequent samples as intro, menu or race; it does not
change game state or clocks. Download log includes all reports and phase markers.

First optimized real Safari observation, **nfs3-perf-20261024T203301Z**, 90.00 seconds of
samples, all game windows visible, no input after the DOM Start:

| Metric | Final observation |
| --- | ---: |
| Steady intro frame submissions | 15.0–15.2 FPS in complete five-second windows |
| Frame interval p50 / p95 upper bounds | 68 / 68 ms |
| Log view wall time | 203.82 ms total, 0.23% of observation |
| Emitted log messages / view updates | 104 / 22 |
| Known mprotect warning occurrences | 45,437, explicitly counted |
| C++ mprotect calls / failures | 45,437 / 0 |
| Presentation/commit wall time, mean | 0.185 ms |
| Legacy proxy wait, mean / maximum | 0.095 / 9.24 ms |
| VM entry wait maximum | 30.4 ms |
| Timer deadline to VM entry mean / maximum | 3.09 / 31.66 ms |
| Original callback interval, mean | 7.83 ms |
| File read mean / bytes read | 0.081 ms / 15,508,356 bytes |
| Application GL requests / native WebGL method calls | 25,243 / 33,259 |
| Legacy main-thread queue calls / synchronous waits | 29,227 / 6,670 |
| Time inside native WebGL methods | 55.48 ms total (GPU time unmeasured) |
| Software submissions / uploads / presentations | 1,320 / 1,320 / 1,322 |
| Palette-converted pixels / Glide geometry draws | 0 / 0 |
| Audio source bytes unavailable | 0 (audible output still unvalidated) |

The final run combines the requested optimized profile with warning aggregation;
the earlier Debug A/B above is the isolated evidence for the log-view fix. No
claim that `-O3` alone caused the FPS improvement is made. The 16 MiB optimized
WASM is smaller than the 69 MiB instrumented reference, but artifact size alone
does not establish gameplay speed.

The existing pacing delay still occupies 25.04 seconds across the final run's
presentations (mean 18.96 ms), and some VM waits remain. Those waits are measured,
not automatically removed: their effect on an actual race and its clock remains
to be checked. No simulation speed scaling was added.

## Manual verification required

1. Leave one game tab active; do not benchmark a hidden/minimized tab. Open the
   port-8001 URL, verify the current performance build ID, press Start game, then
   Enable audio. Record the actual audio-state label and audible behavior.
2. Watch the same intro section for at least 20 seconds. Note gaps, image pacing
   and audible interruptions. Select `menu` and press Mark phase when it arrives;
   test menu response for at least 20 seconds.
3. To repeat the measured scenario choose Chevrolet Corvette (class B), Hometown,
   two laps, assists off (or record the alternative). Select `race` / Mark phase, focus the canvas
   and drive. Record car/track/laps and control keys.
4. While moving with the race clock running, compare **60 seconds of external
   wall time** with the race clock. Report both values, pauses and FPS. Low FPS
   with approximately 60 game seconds is a presentation issue; much less game
   time indicates slowed simulation or stalls. Paused/loading time must be
   recorded separately. Do not “fix” speed by scaling game time.
5. Drive to the finish and wait for results if controls and timing allow it.
   Download log **before reloading**, including on failure, and report the last
   reached screen. Menu display or track loading is not acceptance.

If further isolation is needed after this Safari run, the same build, car/track,
visibility, phase durations and audio activation can be compared manually in an
already installed Chromium browser. Safari remains the validation target. No
browser/tool installation, Modern Patch, multiplayer, commit or push was done.

## Reproduction and evidence

The browser helper requires the already enabled local Safari WebDriver on 4444;
the game itself always runs on 8001. The initial comparisons explicitly used DOM
Start. Later native input succeeded after ensuring window visibility. It saves raw logs, JSON with the snapshots
and a screenshot, and reports hidden game samples as a failed performance run.
Earlier screenshots were black across the whole page. The final visible run
returned an actual cinematic image, inspected alongside its counters. That image
establishes presentation of the intro; menu/race interaction is a separate check.

```
python3 scripts/check-safari-startup.py --directory build/web-profile-debug --start-via-script --log-view immediate --observe-seconds 90
python3 scripts/check-safari-startup.py --directory build/web-profile-debug --start-via-script --log-view batched --observe-seconds 90
python3 scripts/check-safari-startup.py --directory build/web-perf --start-via-script --observe-seconds 90
python3 scripts/summarize-web-performance.py local/web-build-logs/BUILD-batched-safari-script.json --output local/web-performance/summary.json
```

Switch the verified project server to the matching build directory between
profiles. The two reference reports are
`local/web-build-logs/nfs3-profile-debug-20261024T202159Z-{immediate,batched}-safari-script.*`.
Build/check logs and machine-readable summaries are in `local/web-performance/`.
Initial optimized evidence is
`local/web-build-logs/nfs3-perf-20261024T203301Z-batched-safari-script.{log,json,png}`,
`local/web-performance/perf-final-summary.{json,txt}` and `safari-perf-final.log`.
Runtime/asset hashes, launcher identity checks and warning/error preservation
checks passed. Debug probe results are recorded alongside these logs.
The preliminary optimized run `nfs3-perf-20261024T202225Z` began hidden; its
whole-run averages are **not a valid profile comparison**. Visible steady intro
samples later reached about 15 submitted FPS. No claim of a Release speedup over
the already batched Debug intro is made from that run.

## Native menu/race measurement and long-session log fix

Native Start, Enable audio and trusted Return/ArrowUp events targeted at the
canvas were tested once the Safari window was visible. The sequence reached One
Player → Single Race → temporary Player1 → Chevrolet Corvette (class B), Hometown,
two laps, assists off. The original game race was **not completed**.

Before bounding the preview, build `nfs3-perf-20261024T203301Z` supplied:

| Actual race sample (42.84 seconds, audio running) | Observation |
| --- | ---: |
| Glide frame submissions | 1,736, about 40.5 FPS |
| Frame interval mean / p50 / p95 upper bounds | 24.68 / 26 / 28 ms |
| Frame interval maximum | 184.70 ms |
| Glide submission wall time mean | 0.583 ms |
| Presentation mean / existing delay mean | 0.282 / 19.27 ms |
| Legacy proxy wait mean / maximum | 0.228 / 161.94 ms |
| VM entry wait maximum | 5.50 ms |
| Timer deadline-to-VM mean / maximum | 1.53 / 6.66 ms |
| Application GL requests / native WebGL calls | 224,896 / 235,312 |
| Glide scene draws | 35,826, about 20.6 per frame |
| Software image uploads / palette pixels / texture uploads | 0 / 0 / 0 |
| Log view time | 1,385 ms across 9 refreshes |
| Audio callbacks / source bytes unavailable | 1,004 / 0 |
| Audio gaps exceeding one expected buffer interval | 10 |
| Maximum callback lateness | 161.27 ms |

Sources had data, but the main-thread ScriptProcessor callback could not run on
time. Nine windows had single log refreshes of 135–162 ms, corresponding proxy
waits up to 162 ms and audio callback delays up to 161 ms. The earlier change had
bounded refresh frequency, but accumulated full histogram JSON still caused
expensive wrapped textarea layout in a long session. This was the same log-view
bottleneck, not evidence for changing the mixer, physics or threads.

The final preview is bounded; full JSON is removed only from the **view**, never
from the recorded/downloadable data. An isolated real-Safari replay on the same
final build `nfs3-perf-20261024T205132Z` rendered exactly the same captured messages
without running game main:

| Same 205 complete raw messages | Unbounded view | Bounded preview |
| --- | ---: | ---: |
| Characters laid out | 567,214 | 19,480 |
| First refresh | 239.34 ms | 4.82 ms |
| Subsequent refresh median | 137.64 ms | 2.96 ms |

Both cases retained all 205 complete raw messages. `?logView=unbounded` reproduces
the batched-but-unbounded reference with soft wrapping; `immediate` restores the
per-message reference. The replay measures UI layout, not race FPS or audible
output. Evidence: `local/web-performance/log-replay-comparison.{json,txt}`.

The original 42.84-second race sample included an eight-second ArrowUp hold,
accelerating from 0 to 52 MPH. HUD captures show 1:22.25 → 1:48.42 (26.17 game
seconds), against 26.46 seconds of the same page's monotonic clock. Screenshot
and dispatch timing add uncertainty: this is a short, approximately real-time
observation, **not a full-race timing/physics validation**. Steering, braking,
audible continuity and reaching results remain acceptance checks.

Menu-only Glide windows before starting that race (software submissions zero,
Glide submissions >=100 per window) averaged 47.3 FPS across 165.02 seconds;
frame interval p50/p95 upper bounds were 22/24 ms. The background contains
superimposed animated manufacturer text; individual frames do not establish all
visual correctness. Raw reports and screenshots are in
`local/web-performance/nfs3-perf-20261024T203301Z-*.{json,png}`, with filtered
summaries `menu-glide-summary.*` and `race-summary.*`.

The final build `nfs3-perf-20261024T205132Z` was then tested through native menu
navigation, real audio activation and the same Corvette/Hometown/two-lap setup.
It repeated the eight-second ArrowUp hold, then sampled the race with no clock,
physics or thread changes. The captures include a race HUD; this is **real game
execution**, distinct from runtime/resource checks and the standalone log replay.

| Race observation | Before preview bound | Final bounded preview |
| --- | ---: | ---: |
| Sample length | 42.84 s | 54.51 s |
| Average submitted FPS | 40.5 | 41.6 |
| Frame p95 upper bound | 28 ms | 28 ms |
| Longest frame interval | 184.70 ms | 55.78 ms |
| Total log-view work | 1,385 ms / 9 refreshes | 55.8 ms / 11 refreshes |
| Main proxy wait mean / maximum | 0.228 / 161.94 ms | 0.132 / 34.56 ms |
| Audio callbacks | 1,004 | 1,277 |
| Callback gaps > one expected buffer interval | 10 | 0 |
| Maximum callback lateness | 161.27 ms | 14.79 ms |
| Audio source bytes unavailable | 0 | 0 |
| Timer deadline-to-VM mean / maximum | 1.53 / 6.66 ms | 1.54 / 7.86 ms |
| Software image uploads / palette pixels | 0 / 0 | 0 / 0 |

These are the same course/car/settings and input duration, with different sample
lengths and exact trajectories after coasting off the road. Do not interpret the
small average-FPS difference as a controlled renderer speedup. The exact-message
UI replay isolates the correction; the race repetition checks that the long
stalls and late audio callbacks no longer occur in this observed interval.
Zero late events in a short sample is not long-session audible validation.

The final race sample has 2,270 Glide submissions and 2,270 presentations, 48,190
scene draw calls (about 21.2 per frame), 299,450 application GL requests, 313,070
native WebGL invocations and no texture uploads during that interval. There is
no second software image upload/conversion of each race frame. Mean Glide submit
wall time is 0.443 ms; presentation is 0.287 ms; existing pacing remains 19.20 ms.
File reads total 1,818,624 bytes across 111 reads (0.137 ms mean), with zero open
failures in the phase. mprotect calls/warnings both total 27,908, with zero
failures. GPU time and an isolated physics CPU slice remain unmeasured.

Final raw native-session evidence is
`local/web-performance/nfs3-perf-20261024T205132Z-bounded-*.{json,png}`;
`bounded-race-summary.{json,txt}` contains the race-only aggregate. The local
inspection helper records its own WebDriver session, requires visible startup,
uses native actions and closes only that recorded session. For keyboard focus it
uses `canvas.focus()` rather than clicking the canvas center, which could select
an unrelated menu item. Native Return is distinguished from keypad Enter. The
project server is left running on **8001** with the final build; inspection
sessions were closed. No full lap, full race, finish/results, steering/braking
reliability or subjective audio continuity was declared validated.
