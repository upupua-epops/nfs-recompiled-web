# Glide3 pause input: VM admission starvation

## Candidate and scope

**nfs3-glide3-pause-admission-preview-20261102T160549Z**

<http://127.0.0.1:8001/glide3-game-preview/nfs3-glide3-pause-admission-preview-20261102T160549Z/nfs3hp.html>

This is a new, separately staged experimental candidate. It retains the five
fog levels, opaque canvas, Draw/Dispatch sampling, batching, context ownership,
native timing, resolution modes and existing Glide3 storage profile. It does
not replace the main Glide2 URL or any previous preview. Storage remains
`/nfs3-glide3-user`; there is no migration or save-format change in this task.
The only automated game startup used `/nfs3-storage-test-pause-admission-20261102-v1`,
never either real user database. All previous pending changes are preserved.

## User evidence and what it proves

The supplied **152640Z** log is 349,591 bytes, SHA-256
`c04731ab1548086e407a93c4eb177585df3243fa42cf89a40fc24768b779ca5b`.
The user reached pause but could not navigate. This is not an inference from
stopped simulation: stopping world updates during pause is expected.

| Window ending UTC | State at end | Maximum completed VM wait | Timer dispatches |
| --- | --- | ---: | ---: |
| 15:49:10 | active | 19.340 ms | 640 |
| 15:49:15 | transition to pause | 640.719 ms | 551 |
| 15:49:20 | pause | 2078.439 ms | 0 |
| 15:49:25 | pause | 8595.460 ms | 2 |
| 15:49:30 | pause | 2038.599 ms | 2 |
| 15:49:35 | pause | 4882.620 ms | 0 |

Paused windows contain about 900 presentation and Finish requests each and
4996–4999 ms of completed outer VM holds. Individual holds have maxima around
6.8–7.0 ms, not 8.6 seconds. Timer lateness after VM entry tracks the very long
acquisition waits. A wait is reported only when completed: zero completions in
an interval cannot exclude a still-blocked callback. Timings from multiple
threads/scopes overlap and are not exclusive CPU/GPU time. Requests are not
unique visible frames.

The previous [five-level pause review](modern-glide3-five-fog-pause-review.md)
already established the same mechanism in 143426Z. Relevant ownership/input
source fingerprints matched stable 010101Z; no equivalent pause test of that
stable build exists. Fog changes are not a demonstrated cause.

## Mechanism and minimum correction

Before this change, `Mutex::lock/unlock` delegated admission directly to SDL's
recursive mutex. There was no queue preventing the current guest renderer
from immediately reacquiring it ahead of a ready timer/input entrant.
`GetMessageA` explicitly releases VM while waiting in `Window::getMessage`,
then must reacquire it before returning a translated SDL key to native code.
`DispatchMessageA` subsequently calls the real WndProc. The native input ring
uses read/write positions 0x7f7474/0x7f747c, capacity 0x7f7480, and entries at
0x7f6fe0; `sub_4cc970` advances the read position modulo that capacity.
The Modern imports are GetMessageA at 0x53474c and DispatchMessageA at 0x53472c.

The pause frontend includes `sub_4bc6a7` -> `sub_44bdd0` and `sub_434b40`;
the latter calls native finish/presentation function pointers. Glide3 keeps VM
ownership during those graphics contracts. The callback registered at the
game's timeSetEvent call is 0x48ed30; the scheduler records dispatch before
`runThread` acquires VM. Thus a rendering loop can be making progress while
input delivery and this native callback fail to get a turn.

The demonstrated defect is **unbounded barging at VM admission**, reproduced
with the actual SDL/WASM mutex. The old logs do not record the exact blocked
key or an instantaneous owner identity. They identify the occupied rendering
path and delayed callback, not an end-to-end key latency. The new audit below
closes that observation gap for the manual game test; this report does not
claim that test has already passed.

The candidate opts into FIFO admission for the **execution mutex only**, before
guest threads start. Outer acquisitions take tickets; SDL condition waits
release the short metadata mutex until their turn. Recursive acquisition by
the real host owner keeps its existing depth and cannot deadlock behind its
own queued successor. Final unlock advances the turn and wakes contenders.
Another thread's temporary ownership of admission metadata does not invalidate
the current execution owner: that proof uses an atomic host-thread identity.
Host identity is necessary because raw SDL workers can share the default guest
thread ID 1. Other Win32/resource mutexes retain their existing admission.

There is no new FPS cap, sleep, timer frequency/scale change or dropped callback.
The guest still reaches its original release boundaries. The graphics epoch
is flushed and retired by the existing pre-unlock/unmark hook **before** the
next VM owner can run. VM -> graphics gate -> context order, LFB, Finish and
presentation guarantees are unchanged. In particular, VM is not released while
retaining a graphics gate and then reacquired in the inverse order.

Glide2 already releases VM around clear/swap and has its own existing web
presentation wait. That supplies admission opportunities but is not an excuse
to copy pacing or weaken Glide3 ownership. This task changes neither renderer.

## Controlled technical results

`tests/web_vm_admission.cpp` runs eight interleaved legacy/FIFO pairs in Node
with real SDL pthreads. Two contenders represent input and callback 0x48ed30;
the owner executes exactly 2,000 identical protected arithmetic work units in
each run. These are **not GL draws or a race**. Semaphores coordinate readiness;
the FIFO acknowledgement is emitted inside actual ticket allocation. No sleep
is used to guess interleaving. Registered key then timer must precede owner
reentry, including after recursive lock/unlock. The legacy readiness signal
precedes SDL lock entry; its scheduling is variable and some runs admit promptly.

One preserved eight-pair run (`final-web_vm_admission_test.log`):

| Measure | Legacy | FIFO |
| --- | ---: | ---: |
| Owner readmissions while at least one contender remains pending, total | 4540 | 0 |
| Maximum input acquisition elapsed | 26.889 ms | 0.167 ms |
| Median input acquisition elapsed | 0.6875 ms | 0.061 ms |
| Maximum timer acquisition elapsed | 26.806 ms | 0.140 ms |
| Median fixed-work elapsed | 21.746 ms | 21.024 ms |

Elapsed figures include fixture coordination/scheduling, not isolated CPU costs
or a game-performance prediction. Another run with explicit key-before-timer
assertions also passes all eight FIFO repetitions and again reproduces legacy
barging. This proves admission ordering, not a universal real-time latency bound:
one legitimately long outer hold or host suspension can still delay everyone.

`tests/web_pause_input.cpp` pushes ten controlled SDL Up/Down/Enter/Escape
key-downs. They traverse the production SDL-to-WM translator, GetMessageA's
release/reacquire, and DispatchMessageA. A declared WndProc ABI double checks
all keys, stack arguments and execution ownership. WM_CHAR companions are
consumed normally. Every key has all five expected audit stages, monotonic
timestamps and no diagnostic drops. This is not physical keyboard input or a
native pause-menu test.

`web_glide3_threads_test` now runs both legacy and FIFO policies: real guest
threads, TLS/FS+4, cross-thread memory lifetimes, recursive boundaries,
pre-unlock/unmark retirement and a foreign host renderer without lock inversion.
All pass. The host suite retains 56 passing tests. Node fog/menu/config/video
and native DirectInput initialization regressions also pass.

The separately built Safari GPU harness opts into FIFO too. Actual THRASH
RGB565, ARGB1555 (29 checks), ARGB4444 (42), lines (19), raster (5), opaque sky,
LFB, depth, alpha, fog (15 prior + 52 five-level checks), state deltas, sampler,
uniform lifecycle and 640 -> 720 -> 640 mode tests pass. The exact same full
640x480 RGBA readback from the legacy and FIFO pattern runs is byte-identical:
1,228,800 bytes, SHA-256
`964d06367cbf3bc8ed3c323a1a98d13726cb2e023268eb1d00bb7ac669030f15`.
This compares the same scenario; a different previously saved snapshot is not
used as an image baseline. Numeric/probe checks are not Windows visual parity
or real-race acceptance.

Safari startup-only observation runs 20 seconds with no game input. Intro/LFB
progress and timer callbacks are observed, without fatal error. No pause/race
navigation, audible acceptance or race-speed result is claimed. HTTP and local
fingerprints verify 310 source inputs and all five staged artifacts. All 260
protected existing HTML/JS/WASM/manifests remain unchanged; the main build ID
is still `nfs3-modern-texture-clamp-20261029T025113Z`.

## Bounded pause audit

`pauseaudit` is enabled only by the experimental game. It emits one
`[pause-admission]` aggregate per five seconds into the existing bounded,
downloadable history. A fixed 96-event ring records only phase changes, slow
admissions (>=50 ms), pause navigation keys and changes in the native ring.
Recording uses a nonblocking try gate; contention drops diagnostics, counted
explicitly. Publication also never waits for VM or this gate. Existing cached
log/fallback export remains intact. No per-draw logging is added.

Event fields are `sequence, monotonicMs, hostThread, guestEntry, stage, a,b,c`.
The SDK monotonic epoch is the same in browser and pthread contexts.

| Stage | Meaning | a / b / c |
| --- | --- | --- |
| 1 | race observer phase change | previous / next reason / 0 |
| 2 | slow completed VM admission | owner host at request / its entry / elapsed microseconds |
| 10 | normal browser key listener | WM key message / virtual key / 0 |
| 11 | SDL key translated to WM | message / virtual key / 0 |
| 12 | GetMessage result before VM reacquisition | message / virtual key / 0 |
| 13 | GetMessage result with VM reacquired | message / virtual key / 0 |
| 14 / 15 | before / after real native WndProc | message / virtual key / 0 |
| 20 | native ring positions changed, under VM | read / write / capacity |

Only Up/Down/Enter/Escape while the observer reports pause are recorded; no
text/global keyboard trace or consumed/synthetic browser event is introduced.
An exit key can end the phase before all its later stages, which is expected.
Ring progress is not interpreted as a selected menu row or one-to-one key
consumption. `ownerWindows` identifies actual host+guest-entry pairs for completed
outer holds; slow admissions identify the requesting role. The live owner pair
is explicitly approximate (independent atomics), and entry zero is unknown, not
a guessed function. Window totals are approximate and overlap other scopes.
Zero/positive SleepEx arguments are counted only in pause, without adding a
timer to each call. The original clocks, TimerVmLate and sampling policies stay
unchanged. No measured deadline bounds are invented for real input.

## Files and manual acceptance still required

- Shared opt-in admission: `include/lib/mutex.h`, `src/lib/mutex.cpp`,
  `include/lib/winapp.h`, `src/lib/winapp.cpp`.
- Bounded observational hooks: `include/lib/pauseaudit.h`, `src/lib/pauseaudit.cpp`,
  `src/lib/window.cpp`, `src/lib/winapi/user32.cpp`, `src/lib/winapi/kernel32.cpp`.
- Preview: `experiments/modern-glide3/game_preview.cpp`, `game_preview.html`,
  `race_clock_observer.h`; isolated GPU opt-in in `CMakeLists.txt` and
  `loader_harness.cpp` in that directory.
- Tests: root `CMakeLists.txt`, `tests/web_vm_admission.cpp`,
  `tests/web_pause_input.cpp`, `tests/web_glide3_threads.cpp`.
- This report and manual-validation/review links. Ignored evidence is under
  `local/pause-admission-review-v1` and `local/glide3-feasibility`.

One manual session, keeping the previous 1280x720/High/Full/Fog setting:
start a race, open pause, move Up/Down several times, open an option/submenu
without changing values and cancel back, resume, then repeat that cycle.
After the second resume, drive about 45–60 seconds and download the log while
still racing. Report whether each key visibly moved the selection and whether
opening/return/resume stalled. No markers, console, manual timing or complete
race is required. The log will separate paused admission/input stages from
valid active-race clock intervals. **Real pause responsiveness and post-fix
approximately 1x race speed remain pending this user test.**

No commits, push, dependency installation, Modern binary changes, save writes
against real user namespaces by automation, or main/stable artifact replacement.
