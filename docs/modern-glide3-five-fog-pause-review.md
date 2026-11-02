# Five fog levels and pause-menu latency review

Follow-up: [VM admission starvation correction and bounded input audit](modern-glide3-pause-admission.md)
uses the subsequent 152640Z manual log. Its real pause-menu validation remains
pending; the review below retains the evidence and limits of the earlier task.

## Candidate and removal

**nfs3-glide3-five-fog-preview-20261102T152640Z**:
<http://127.0.0.1:8001/glide3-game-preview/nfs3-glide3-five-fog-preview-20261102T152640Z/nfs3hp.html>.

Active source exposes only **Off, Original, Medium, High, Extreme**. The shared
enum, valid-value checks, C++/GLSL density helper, Advanced-only native draft
list, text resolver, resource transformation, preference bridge and live GPU
fixtures no longer expose the retired sixth level or either of its formulas.
The owned list is again 16 bytes: one draft word and five text IDs plus the
zero terminator. Text tables contain 1960 entries; Advanced's cascade capacity
is five. The main Graphics menu retains its original navigation and has no
duplicate selector. Existing five-level Done/Cancel/Escape behavior is retained.

The native tables, Q interpolation, RGB fog color, alpha, native Off/missing-table
gates and five remaining formulas are unchanged. The new resource layer
`local/web-data-glide3-five-fog-v1` is a copy of the verified existing five-level
Glide3 overlay with a refreshed complete asset manifest. The shared staging
transformation again produces five levels from original Modern resources.
Reference resources, generated game/driver translations and previous overlays
are not overwritten. The functional main Glide2 binary stays immutable; source
changes apply to both backends through the shared helper/menu/controller.

Schema 2 and the existing namespaces remain unchanged. Remote preflight accepts
the exact old stored name `castillayleon` only as a migration input. After the
entire manifest/payload snapshot passes validation, only that preference becomes
`original`. Existing committed files/hashes remain in the snapshot, and the
ordinary serialized transaction commits the updated manifest. The previous
committed preference remains reported until transaction completion. Failure
retains the old database and the pending migration; explicit retry uses the same
queue. Existing five preferences are restored without migration/writes. Unknown
names or invalid schemas/payloads are rejected rather than reset. Runtime setters
reject the retired name/ordinal. Remaining occurrences of that name in active
code are solely this compatibility read and migration fixtures. Historical
reports/frozen artifacts preserve their original evidence.

The preview uses `/nfs3-glide3-user`; it neither imports nor opens `/nfs3-user`.
Automated browser checks use random `/nfs3-storage-test-*` namespaces. No game
save format, physics, timer, clock, batching, context ownership or synchronization
behavior is changed. One stale descriptive `fogBackendPolicy` string is corrected
to describe the five supported levels; it is not a measured active level.

## Evidence examined for pause latency

The two user logs belong to **143426Z**, not the new candidate:

- `browser-log.txt`, SHA-256
  `7f1f03e44144355a9647c2d6894308ab3cbac10bbc49628d4041a2c77dc427c2`.
- `browser-log-2.txt`, SHA-256
  `42ec042f3a657e891d73e9d8352d6d2e5634722c6559f2615575b351772cafeb`.

Their active-race totals are respectively 70.140625/70.14304004 seconds
(0.99996557x), and 49.234375/49.23757983 (0.99993491x), inside their recorded
tolerances. These exclude pause/countdown intervals and do not measure menu
response. Both configurations record real 1280x720, High and View Distance Full.
The first log explicitly records confirmation of the old preference at 14:46:51.
Its historical policy-description string saying Original-only is stale and is
not used as evidence of the effective density.

Windows below are aligned by `glide3-summary.nowMs/windowMs` and the neighboring
`preview-performance.nowMs`, not by the delayed publication of race summaries.
UTC labels are included only to locate the reports. Transition windows contain
mixed phases; their last reason is not assumed to label every operation.

| Window ending UTC | Last phase | World updates | Presentation requests | grFinish | Timer dispatch/completion | Max VM acquisition wait |
| --- | --- | ---: | ---: | ---: | ---: | ---: |
| 14:48:17.536 | active | 320 | 319 | 0 | 640/640 | 9.360 ms |
| 14:48:22.537 | active | 320 | 320 | 0 | 640/640 | 8.979 ms |
| 14:48:27.537 | transition to pause | 50 | 993 | 942 | 104/103 | 1700.439 ms |
| 14:48:32.537 | pause | 0 | 1127 | 1126 | 0/0 | 0.020 ms completed waits |
| 14:49:34.797, second log | transition/countdown | 244 | 1283 | 1047 | 503/504 | 1481.320 ms |

All these are approximately five-second windows. Presentation API requests are
not unique visible frames. The paused window submits about 225 requests/s, not
an established 225 visible FPS. It has 1,794,537 triangles, 136,313 draws and no
uploads/readbacks, versus 1,534,566 triangles and 147,570 draws in the preceding
active window with 320 requests. Less geometry per request does not mean low
total work or responsive input.

## Demonstrated mechanisms and boundaries

1. **Timer admission is delayed, rather than the race clock running slowly.**
   In the first transition, raw dispatch lateness has maximum 2.019 ms, while
   `timerVmLate` reaches 1702.219 ms and VM acquisition reaches 1700.439 ms.
   In the second transition the corresponding values are 2.020, 1481.599 and
   1481.320 ms. `timer.cpp:112–124` records dispatch before `runThread`;
   `winapp.cpp:316–322` allocates thread state and acquires the execution mutex
   before recording entry to guest callback 0x48ed30. Large post-dispatch entry
   delay and real VM contention are demonstrated; a late OS timer wakeup of
   comparable duration is not recorded.
2. **Zero completed waits/callbacks do not prove a healthy stopped timer.**
   Cumulative dispatch/guest-entry/completion counts are 13552/13552/13552 at
   14:48:22, and 13656/13655/13655 at both 14:48:27 and 14:48:32. Thus one
   callback remains in flight with no additional observed guest entry over
   an entire reporting window. The statically identified game timeSetEvent
   call registers 0x48ed30 (`nfs3hp.23.cpp:19045–19056`); the translated audio,
   software and Modern graphics DLLs do not import timeSetEvent. No per-callback
   address/stage trace exists for that transition. The supported conclusion is
   an outstanding pre-entry callback in the observed timer path, not that pause
   intentionally canceled all timer work. A blocked acquisition is measured
   only once it completes, so the following small VM-wait maximum cannot rule
   out an ongoing blocked waiter. The scheduler executes callbacks serially.
3. **The paused rendering path occupies the VM almost continuously.**
   The last paused window records 4999.067 ms in 1127 completed outer VM holds,
   maximum 5.260 ms, and only 0.720 ms in 1127 completed Thread::sleep calls.
   The transition records 585,960 such calls totaling 80.724 ms, maximum 0.040
   ms. These are very short waits/polling, not evidence of useful sleeping.
   Arguments/callers are not recorded, so not every call is labeled SleepEx(0).
   The actual zero-delay path is a concrete suspect: SleepEx unlocks/relocks VM
   (`kernel32.cpp:1197–1205`), Thread::sleep calls SDL_Delay (`thread.cpp:97–100`),
   and the installed Emscripten pthread implementation waits on a futex only
   for a positive duration (`library_pthread.c:65`). Repeated immediate
   reacquisition can starve another waiter; this is not proof that one critical
   section itself lasts 1.7 seconds.
4. **Synchronization/render work is real, but overlapping.**
   The paused window records 1331.945 ms in 1126 Finish scopes (maximum 1.860
   ms) and 2423.186 ms of legacy proxy wait. Glide3 dispatch retains execution
   ownership during the graphics call (`runtime_api.h:189–203`); Finish uses
   actual glFinish and its synchronous SDK proxy (`webgl_device.h:154–160`).
   Publishing commits the canvas without a desktop-style blocking swap wait.
   These waits overlap Finish/context/VM-held times and must not be summed as
   exclusive CPU/GPU time. There is no recorded single 1.7-second Finish call.
5. **There is an actual input admission point, but no end-to-end key timing.**
   SDL KEY_DOWN/UP is translated to WM_KEYDOWN/UP in `window.cpp:219–354`.
   GetMessageA releases VM while waiting for SDL, then reacquires VM before
   returning the message (`user32.cpp:323–332`). Native input consumption uses
   a protected ring (`sub_4cc970`, `nfs3hp.31.cpp:24760`); menu update/return
   paths include `sub_44bdd0` and the pause flag at 0x7d36a0. The log does not
   timestamp key arrival, dequeue, VM reacquisition, native consumption and
   selection update. High presentation rate therefore neither measures nor
   disproves the user's input lag. The particular delayed key/thread and any
   native repeat/debounce dependency remain unproven.

Stopped world updates during pause are expected. A pending global timer's
failure to enter and input admission delay must be investigated separately;
the active-race 1x result does not validate those paths. The demonstrated
bottleneck is VM admission/occupancy during an unpaced, synchronization-heavy
menu loop. It strongly supports a starvation mechanism, but the exact chain
causing a particular menu action's latency is not closed by these logs.
No lag optimization is implemented, and no causal attribution to fog is made.

## Comparison and next discriminating check

Source fingerprints for timer, mutex, window, WinApplication, user32,
DirectInput device, WebGL device, serialized bridge and diagnostics are identical
to both stable 010101Z and five/six-level predecessor 132946Z. No matched manual
pause-latency capture of those stable builds is available in the inspected local
evidence. Static equality does not prove the symptom existed or did not exist
there; the change in fog is not an established regression cause.

Glide2 differs at a relevant boundary: grBufferClear/grBufferSwap release VM
while doing host rendering (`glide2x.cpp:597–608`), and Renderer::present includes
its existing 16-ms web pacing (`renderer.cpp:355–364`). This supplies longer
admission opportunities. It is a code comparison, not a matched measurement or
permission to copy pacing, remove Finish, weaken ownership, or impose an FPS cap.
In particular, the current acquisition order is VM -> graphics gate -> context.
Unlocking VM while retaining the graphics gate and then reacquiring VM can
invert this order against a second guest thread. A naive Glide2-style unlock
inside grFinish is therefore not an approved or demonstrated-safe correction.

The next minimum latency investigation should collect bounded pause-only
event-to-VM-to-native-consumption timing, identify the callback waiting stage,
and count SleepEx arguments/caller/thread. Aggregate native pause-entry/exit and
selection-change timestamps using the existing monotonic timebase; no global
keyboard/text logging or per-triangle traces. This can distinguish delayed
message delivery, VM reacquisition, callback starvation and native menu polling.
Another generic race log without these fields would not close that gap. Such
instrumentation/optimization is not included in the five-level candidate.
An isolated timer/VM/input-admission reproduction with explicit synchronization
and a fixed pause-like THRASH workload is also appropriate before changing that
ownership protocol; it must remain distinct from real keyboard latency in-game.

## Verification and manual scope

- 56 host checks pass, including the new targeted retirement migration test.
- Node/WASM Fog, five-entry native navigation/Done/Cancel/reopen, native config
  writer and SDL guest-thread regressions pass.
- Safari Glide3 retains 15 prior fog checks and 52 five-level checks, plus
  formats, alpha/depth, line, LFB, state/sampler/context and video-mode regressions.
  Original's full synthetic RGBA image matches the previous candidate exactly.
- Safari executes the actual Glide2 shader strings: 50 complete RGBA comparisons
  of the five remaining levels are exact. This is not a full Glide2 game test.
- Real Safari IDBFS tests restore all five values and migrate the retired value
  after reload, preserving manifest fields and every native payload hash in an
  explicit synthetic namespace. Error/uncertain/abort/retry/Web Lock regressions
  pass. The first test's JSON-order assertion was corrected: WebDriver dictionary
  transport changes key insertion order, while structural equality and native
  hashes pass. Node fixtures cover migration failure/retry and both namespaces.
- Existing main/stable artifacts remain protected; no commit or push is made.

Evidence: `local/fog-five-pause-review-v1`, GPU probe logs, and isolated Safari
storage evidence `local/storage-test-9btdw1av`. Native saved-race/ghost/replay
functional restoration remains a separate manual validation task.

Manual check of this candidate: wait for restoration/migration completion,
verify Original if the retired value was stored, and verify exactly five values
in Graphics -> Advanced Graphics -> Fog. Confirm/reopen or cancel an edit as
usual. The user may assess the existing pause symptom; this build does not claim
to fix it. No completed race, markers or console commands are required.
