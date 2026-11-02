# 152303Z: stationary race and opening vehicle workload

## Scope and evidence

Analysis only. No engine, generator, renderer, resources, quality, physics,
timing, build or browser changes. Existing batching, grouped validation,
context ownership, opaque presentation and temporary MEMFS remain intact.
No commit or push.

The new input is `nfs3-glide3-game-preview-20261101T152303Z-browser-log-3.txt`:
656,476 bytes, 732 lines, SHA-256
`d4315e6d531b2c18803d71a0a65fa00957408690085d97583fecefad3d310f9e`.
All structured records parse. Page/manifest/JS/WASM coherence is recorded.
The download retains 36 diagnostic windows and a coherent cached summary,
without a summary error. No fatal/assertion/missing-contract error is recorded.

The detailed moving comparison uses the preserved first 152303Z log analysed
in [the preceding review](modern-glide3-grouped-ranges-race-review.md).
Its original Downloads file is no longer present, but the exact ignored copy
and parsed records remain available and match the previously recorded hash.
The other moving result of approximately 0.919 is user-reported; its separate
raw log is not available for independent window-level recalculation here.

Both available runs record 1280x720, High Car/Rear View/Horizon/Effects, Full
View Distance, Fog Original and an enabled mirror. No active configuration
change is recorded. These are the same build, not another mutex optimization
A/B. No per-car identity or exact replay is available.

## Timing: shorter opening deficit, not its complete disappearance

| Valid total | Moving | Stationary |
| --- | ---: | ---: |
| Real seconds | 110.1653401 | 71.9835 |
| Simulation/current-lap seconds | 101.828125 | 71.5625 |
| Simulation/real | 0.9243208882 | 0.9941514375 |
| Independent HUD/real | 0.9244217294 | 0.9943871068 |
| Native deadline resets | 9 | 1 |
| World updates | 6517 | 4580 |

The stationary total loses 0.421 seconds. Its deviation still exceeds the
observer's endpoint tolerance of +/-0.0008992335809, so the entire measured
run is not certified as exactly real-time. The first partial active interval
has 1.625 game seconds in 1.937600098 real seconds. The next complete windows
are 0.89374, 0.99582 and 1.08954, with the latter recovering debt. From valid
real second 16.9479 to 71.9835 the mean is 0.999921, without another reset.

The observer records hidden intervals around the beginning: the current
configuration excludes 996 hidden and 215 countdown sample intervals, totalling
8.277600098 seconds. These are excluded from the valid ratio. No new hidden,
pause or discontinuity count accumulates during the complete active windows.
Do not claim identical wall-clock coverage of the two starts. The final cached
summary precedes the download; the download time is not a measurement endpoint.

Scheduler hooks report no world-counter mismatch, resync or backlog anomaly.
The final one-request difference between world updates and presentations is a
sample-boundary count, not evidence of another simulation step. Presentation
requests are not verified unique visible frames. The 1.08954 recovery window
is not evidence of an accelerated game clock.

## Geometry while the camera's reference block stays fixed

Fourteen unique fully active cost windows match the clock's actual
`sampleMonotonicMs` and `previousPublicationMonotonicMs` endpoints to within
0.01 ms. One stale repeated publication is deduplicated. Values below are
per world update, not per real second, to avoid confusing more updates with
more detailed geometry.

| Stationary valid real interval | Simulation/real | Main vehicle primitives/update | Main track | Mirror track | Mirror vehicles |
| --- | ---: | ---: | ---: | ---: | ---: |
| 1.94-6.94 s | 0.8937 | 2756 | 1971 | 2637 | 0 |
| 6.94-11.94 s | 0.9958 | 1737 | 1961 | 2655 | 0 |
| 11.94-16.95 s | 1.0895 | 604 | 1902 | 2711 | 0 |
| Last approx. 30 s | 1.0000 | 487 | 1870 | 3027 | 0 |

Both views retain reference block 0. No terrain LOD transition or geometry-buffer
rejection is recorded. This does not freeze every terrain triangle: selected
block counts and emitted geometry vary somewhat, and the mirror workload rises.
Nevertheless the terrain stays substantial while main vehicle primitives fall
about 82%. Unknown primitives are approximately 987/update in the first complete
window and approximately 989 in the next several windows; their later decline
to about 800 is after simulation has stabilized.

Main vehicle producer inclusive elapsed drops from 4.03 to about 0.71 ms/update.
The main track stays near 2.8-2.9 ms/update and mirror track grows from about
4.54 to 5.0 ms/update. Vehicle elapsed per primitive stays near 1.45-1.5 us;
the main change is its amount of work. These producer spans include nested
dispatch and possible waits and must not be added to backend/VM timers.

Across the first seven complete windows, the moving run averages 9504 requested
primitives/update versus 6653 stationary. Main vehicles contribute 3091 versus
974; combined track views contribute 4650 versus 4689. Simulation ratios over
these approximately 35-second sets are 0.78545 versus 0.99706. Starting offsets
differ, and the moving run changes track sections, so these are not identical
scene replays. The within-stationary progression is the stronger control.

The corrected attribution records no table overflow or direct-list conflict.
About 14.44% of stationary primitives remain unknown. The vehicle category
includes player, opponents and associated vehicle geometry. Approximately one
real THRASH triangle export is observed per attributed main vehicle primitive;
it does not identify individual opponents or their LOD/model.

## Dispatch and waits

Backend/runtime buckets are independent of the worker cost publications. The
following comparisons use the first three eligible approximately five-second
backend buckets in each run, normalized within those buckets; they are not
assigned a worker ratio using the log publication timestamp. Their boundaries
and sampled primitive mix differ between runs.

| Opening backend metric | Moving | Stationary |
| --- | ---: | ---: |
| Requested triangles/presentation | 10002 | 7198 |
| Actual GL draws/presentation | 748 | 550 |
| Inclusive dispatch us/requested triangle | 1.387 | 1.367 |
| Inclusive dispatch ms/presentation | 13.87 | 9.84 |
| Other-mutex acquisitions/requested triangle | 1.093 | 1.092 |
| Context acquisitions/presentation | 3 | 3 |
| Presentation requests/real second | 48.07 | 63.60 |

There is no sustained improvement in cost per primitive. Dispatch varies by
bucket, approximately 1.27-1.58 us/triangle in the stationary opening, and is
about 1.48 us/triangle in its last six backend buckets. Raw sampled stage means
also do not show a uniform speed-up: the empty-scope calibration itself is
higher in this session. Do not subtract it blindly, extrapolate tiny sampled
durations into a precise CPU budget, or infer GPU execution time.

Stationary VM-held elapsed per presentation falls from about 16.36 ms in the
first backend bucket to 12.76-14.1 ms in the following buckets, versus roughly
18.9-20.7 ms during the moving opening. The native world interval is 15.625 ms.
This is consistent with serialized drawing work leaving less room for timely
timer execution when the scene is heavy. It is an elapsed occupancy indicator,
not exclusive CPU utilization or proof of GPU saturation.

Mean timer lateness at VM entry drops from about 7.7 ms to 3.0 ms stationary;
the first three moving buckets are around 9.0-9.9 ms. This is schedule-to-VM
entry lateness, not an additional independent wait budget. VM waiter totals
can overlap across threads. Other-mutex maxima stay below 0.18 ms in eligible
stationary buckets and the graphics gate is tiny; no long mutex stall or
per-triangle context handoff is demonstrated. Proxy elapsed also falls but
does not isolate its causal contribution or cover every possible queue.

No eligible backend bucket records a texture upload, readback, explicit finish
or uniform-location query. Necessary submission/transfers and presentation
still occur; these zero counters are not absence of rendering work.

## Conclusions and next test

Established: this same-build stationary control retains Full/High terrain and
mirror work while a large part of main-view vehicle geometry disappears, the
deadline stops resetting and the simulation recovers. It strengthens the
vehicle-visibility explanation substantially compared with the moving runs.
The improvement does not require another mutex change, reduced quality or a
new clock policy. Grouped validation remains active in both runs.

Still unproven: which rivals/model/LOD contribute, whether transformation,
translated export/ABI work, vertex handling, state submission or GPU work is
the dominant remaining vehicle-dependent cost, and how much of the moving
run's changing terrain/unknown work contributes. AI is not shown to stop when
cars leave the view. Neither an inherent physics slowdown nor a GPU bottleneck
is established by these counters.

The user's observation that Glide 2 did not have this slowdown is important:
the current result must not be accepted as an unavoidable property of Full/High
or the native game. The drivers and bridge paths differ, however, and there is
no equivalent-scene Glide 2 timing/cost capture here to assign their difference
to one function. This does not reopen a broad visual-parity comparison.

The next useful test is **technical, not another generic manual race**: replay
the real `_THRASH_drawtri` path with fixed terrain/mirror work and approximately
500 versus 3000 vehicle-style triangle exports per update. Hold state, geometry
ordering and textures fixed within each workload, then compare its full DLL/ABI
path with an equivalent isolated backend submission of the same commands.
Measure ownership/ABI, typed dispatch, range/decode/preparation and actual batch
submission separately, including waits; compare full GPU images, GL work and
synchronization boundaries outside timing. This is a probe comparison, never
a proposal to bypass the DLL or its validity checks in the operational path.
It can distinguish a per-export/import CPU cost from actual draw submission
before another optimization. If CPU work cannot explain the difference, a
verified GPU timing method is needed rather than calling CPU submission time
GPU time. No such benchmark, implementation or new build is added here.
