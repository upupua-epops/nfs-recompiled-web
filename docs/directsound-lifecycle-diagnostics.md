# DirectSound callback and buffer lifetime

This validated audio state is saved by checkpoint
**7f1456557f732426bfde14b27469ad5f4e61eda0**. The subsequent active build and
geometry follow-up are described in [window geometry diagnostics](window-geometry-diagnostics.md);
the artifact/serving commands below identify the preserved audio build.

Investigation date: 2026-10-25. Checkpoint `63106b4` and the functional
audit documents are preserved. The initial investigation made no commits or pushes;
the later user-authorized checkpoint includes this work and its manual validation.
This task changes
only DirectSound synchronization, PCM publication and buffer lifetime, with
focused tests/build configuration. No persistence, geometry, CRT instruction,
physics, simulation-speed or FPS work is included. VirtualProtect is unchanged.

## Evidence and classification

The [functional audit](modern-functional-audit.md) originally classified S2 as a
static concurrency risk. This investigation establishes controlled failures of
the synchronization/lifetime contract, **not a reproduced crash in a race**.
The user's previous successful race with build `nfs3-modern-perf-20261025T142100Z`
remains valid within its reported scope. It is not transferred to this build.

Evidence is ignored under `local/directsound-lifecycle/`: original backend
snapshots, the initial instrumented fixture, before/after test logs, build logs
and Safari logs/canvas captures. No game binary or resource was added to Git.

| Finding | Evidence | Classification |
| --- | --- | --- |
| Play/Stop can mutate a borrowed callback list | Before-fix barrier test: while the callback held SDL's stream lock and had borrowed a real list entry, a worker completed Play, Stop or restart before the callback exited. | Confirmed synchronization defect. Actual race crash was not forced. |
| Destroyed buffer remains listed | Same test released an app-owned AudioBuffer through `WinApplication::freeResource`: the resource disappeared while its exact pointer remained in the playing list and was already borrowed by the callback. | Confirmed stale-pointer lifetime defect. The fixture deliberately returned before dereferencing it. |
| Repeated Play duplicates membership | The real backend listed the same buffer twice after two Play calls. Stop removed both. | Confirmed defect; repeated Play should continue the existing playback, not create another list entry. |
| Cursor readers lack callback synchronization | The old playStart/playStop getter completed while the callback was gated with the stream lock held. Source shows the callback updates playStart. | Confirmed missing synchronization; an actual simultaneous scalar access was not deliberately executed. |
| Unlock already serializes its counter | Old Unlock waited for the gated callback. | Correct existing behavior, retained. |
| Guest writes alias callback-visible PCM | Old Lock returned the live ring allocation, not its already allocated staging buffer. Those writes occurred outside the stream lock; the callback reads that allocation. | Source-supported data-race risk. Fixed publication test verifies separation; no torn sample was claimed observed. |
| Final COM Release leaves playback alive | A separate probe called actual registered stdcall methods: AddRef -> Release(1) retained correctly; final Release(0) left backend present and listed while the interface slot was reusable. | Confirmed release/reuse defect, independent of the deliberately blocked callback. |
| Device/backend destruction order | Application resources can delete AudioDevice before its buffers. Before-fix callback userdata and buffers referenced AudioDevice directly. | Ownership constraint: simply adding stop() to the old buffer destructor would introduce a device use-after-free. The fix must preserve the stream until buffers detach. |

The reference contract for repeated Play is Microsoft's
[IDirectSoundBuffer8::Play documentation](https://learn.microsoft.com/en-us/previous-versions/windows/desktop/ee418074(v=vs.85)):
an already playing buffer continues playback. The implemented subset still does
not claim all DirectSound flags, formats, 3D interfaces or arbitrary multi-device
behavior.

## Threads, locks and the concrete sequence

Installed SDL is 3.4.2. Its Emscripten backend invokes playback iteration from
the browser main thread (`SDL_emscriptenaudio.c:259..295`). The recompiled game
uses a worker, and timer-entered guest work is serialized by the VM execution
lock. The audio callback does not take that VM lock. SDL's playback iteration
holds the device lock and acquires the stream lock before the stream callback.
See [SDL_LockAudioStream](https://wiki.libsdl.org/SDL3/SDL_LockAudioStream) and
[SDL_AudioStreamCallback](https://wiki.libsdl.org/SDL3/SDL_AudioStreamCallback).

The original failure sequence is:

1. SDL callback obtains its stream lock, selects an entry from playingBuffers,
   and retains the iterator/pointer before mixing that source.
2. Guest worker calls Play/Stop; neither operation takes that lock. Vector growth
   can invalidate the iterator; erase can change the entry being visited.
3. Alternatively, freeResource destroys the borrowed buffer and its guest PCM
   mappings without removing it from playingBuffers.
4. The callback resumes with an invalidated iterator or freed buffer pointer.
   A successful mprotect return does not make this lifetime valid.

The controlled test stops at step 3 and checks the broken invariants. It does not
dereference freed C++ storage or rely on undefined behavior to obtain a crash.

## Minimal runtime corrections

`include/lib/audio.h` and `src/lib/sdl-backend/audio.cpp` now use shared
AudioPlaybackState for the stream, callback userdata and playing list. Device
and buffers retain that state. Each buffer detaches under the stream lock before
its samples/mappings are freed. The last owner destroys the SDL stream outside
the callback, so deleting the device resource first remains safe.

Play/Stop lock order is:

1. Worker-only control mutex, to serialize list-change and pause/resume decisions.
2. SDL stream lock, held only for the membership change; Play is idempotent.
3. Release the stream lock **before** SDL device pause/resume or any device proxy.
4. Release the control mutex.

The callback never acquires the control mutex or VM/resource-table lock. It uses
the stream lock SDL already holds. This avoids an inversion with SDL's
device-then-stream order. No busy-wait or new long/blocking operation was added
to the production callback. Barriers and their waits exist only in the separately
compiled test backend; production game symbols were checked for their absence.

Cursor reads use the same stream lock as callback writes. Lock now returns the
existing staging allocation. Unlock copies only the published range, including
a wrapped second piece, into callback-visible PCM under the stream lock and
updates the existing write counter. The DirectSound Unlock wrapper supplies its
real offset. No stream lock is held across guest sample generation or across
Lock/Unlock API calls. The original ring positions, Stop/restart cursor behavior,
sample rate (22050), stereo S16 format and mixing algorithm remain unchanged.
Already queued SDL samples are SDL-owned; this task does not redefine queue-tail
or the broader unsupported DirectSound modes.

`IDirectSoundBuffer` has a dedicated final-Release wrapper at unused method slot
`0x400090`; other COM classes keep their existing release behavior. Nonfinal
Release preserves the backend. Final Release frees the app-owned AudioBuffer
before returning the interface slot to the existing pool. The primary buffer's
non-owning cache moves from a process-global index to the application and is
cleared on final Release, preventing reuse of a freed primary interface. No
virtual methods or extra fields were added to the guest COM object layout.
The underlying DirectSound device remains app-owned until application teardown;
this task does not redesign other COM/device or unsupported 3D-interface lifetimes.

## Deterministic test and results

`tests/web_audio_lifecycle.cpp` links the real backend compiled separately with
NFS_AUDIO_LIFECYCLE_TEST. Its callback barrier runs immediately after borrowing
the actual list entry. A condition-variable handshake establishes callback
entry, control attempt and release; a sequence number records callback exit and
operation completion. The final probe interposes the backend's actual
SDL_LockAudioStream call only in the test target, then calls the real SDL function;
the coordinator waits for that lock attempt, not just for the mutator thread to
start. Missing locking cannot pass merely because the worker was scheduled late.
The five-second wait is a failure watchdog, not a delay
used to create the interleaving. There are no arbitrary sleeps in these tests.

The initial fixture's baseline mode waited for the unsafe operation to finish
while the callback was still gated. That mode and initial source snapshot are
preserved locally as evidence; the checked-in regression fixture now requires
the corrected ordering and does not include the obsolete baseline modes.

| Scenario | Before | After |
| --- | --- | --- |
| Play / Stop / restart / app-resource release / cursor read | Operation completion sequence 1, callback exit 2 | Callback exit 1, operation completion 2 |
| Unlock counter publication | Callback exit 1, operation completion 2 | Same correct ordering |
| Duplicate Play | Two entries for one buffer | One entry; stop/restart still works |
| App-resource release during borrowed callback | Deleted resource still listed | Detaches after callback exit, then frees; no stale entry |
| Final COM Release | Backend retained and still listed after interface slot became reusable | Backend absent/not listed; reusable interface and primary cache tested |

Additional passing checks cover:

- A live dummy-device callback, not only explicitly requested stream callbacks:
  last-buffer Stop completes after callback exit with device/stream locks active.
- Guest staging edits do not change live PCM until Unlock; wrapped publication
  preserves untouched bytes. Actual stdcall Lock/Unlock returns two correct
  pieces and copies their bytes to the expected ring offsets.
- Device destruction before buffer destruction: buffer Play/Stop and final
  release still have a valid stream/state.
- Actual COM Release during a borrowed callback, nonfinal references, freed
  backend lookup, interface slot reuse and primary create/share/release/recreate.

The final probe reports AUDIO-LIFECYCLE-TEST-PASS / PROBE-EXIT:0. Modern API and
real-PE tests, timers and PlaySound probes pass. Worker fatal diagnostics retain
their expected guest exit 42. Audio tests use SDL's dummy driver: none constitutes
audible validation. This is synchronization/ownership evidence, not exhaustive
interleaving exploration, a thread-sanitizer run or full DirectSound conformance.

To build and repeat the focused technical check using existing tools:

```sh
source "/Volumes/WD Black SN770 2TB/Development/emsdk/emsdk_env.sh"
NFS_WEB_MODE=debug bash scripts/build-web.sh
node scripts/run-web-probe.cjs build/web-modern-debug/web_audio_lifecycle_test.js
```

Debug remains separate from the Release game build. The existing approved SDK,
SDL port and local caches were reused; no dependencies were installed.

## Identified build, Safari and verification limits

New build: **nfs3-modern-audio-lifecycle-20261025T182652Z**.
Directory: `build/web-modern-audio-lifecycle`, Release -O3 -g2, assertions 1,
existing MMX/FPU/performance settings unchanged. It was configured separately to
preserve the manually tested older performance artifacts. Build/link succeeded;
HTML/JS/WASM/data hashes, launcher ID checks and all 972 packaged resource hashes
pass. The original staging and reference inputs were not changed.

The previous server PID 33371 was verified by listening port, command and checkout
working directory before it was stopped. Only that project server was restarted.
The main URL now serves the new build on the same port:

```sh
python3 scripts/serve-web.py --directory build/web-modern-audio-lifecycle
# http://127.0.0.1:8001/nfs3hp.html
```

The existing default `build/web-modern-perf` directory still contains the prior
manually tested build; use the explicit directory above to reproduce this exact
artifact. A later default build will compile the current sources into that
default directory with its own new ID. Check the visible/logged ID each time.

Real Safari 26.2 loaded matching page/server/WASM/worker IDs with isolation enabled.
Initial WebDriver Start clicks did not invoke the handler. The same page Start
handler was then invoked by a **DOM diagnostic click**, after which actual game
main, SDL, translated drivers, context/presentation and the intro ran. This is
real game execution, but not proof of a native Start click or audio activation.

Whole-window WebDriver screenshots were black, including HTML outside the game.
Reading the real game canvas through toDataURL succeeded: saved images show the
intro and then the actual main menu. There were no recorded fatal errors. Native
key events reached the canvas (trusted Escape/Enter/ArrowDown; send-keys Enter
also reported keyCode 13), but no changed selection/submenu was demonstrated.
Native pointer actions did not produce the expected mousedown. Do not count
those as a passed navigation test or attribute them to this audio correction.
No guest state or player name was assigned to simulate an interaction.

At the end of automation, technical interleavings, compilation/link, real Safari
game startup and visible main menu had passed; navigation, a complete race,
repeated-race lifecycle and audible quality still required the user. The later
manual validation below supersedes that pending status only for the user's two
reported sessions. No race was started or completed by this automation. The 60
explicit CRT sites and partial PlaySound subset remain documented and unchanged.

## Manual validation and source/checkpoint review

The user subsequently validated this exact build in Safari 26.2: approximately
five minutes racing followed by an in-game restart without a page reload and
correct audio afterwards; in a separate session, a completed race followed by
starting another without reloading, with correct audio throughout. The two logs
contain no recorded fatal abort/assertion/exception and no counted source-short
samples. Audible correctness is the user's report, not inferred from counters.
See [manual validation](manual-validation.md) for sizes, hashes and scope. No car,
course, mode, lap count or audio-setting coverage beyond those sessions is claimed.

The runtime correction is present in the Git working-tree diff, not only in
documentation or generated output:

- `src/lib/sdl-backend/audio.cpp` and `include/lib/audio.h`: stream/list ownership,
  synchronization, detach-before-free, idempotent Play, staged publication and
  synchronized cursor reads.
- `src/lib/winapi/dsound/idirectsoundbuffer.cpp` and its header: final buffer
  Release, primary-cache clearing and wrapped Unlock offset propagation.
- `src/lib/winapi/dsound/idirectsound.cpp` and `include/lib/winapp.h`: application-
  owned non-owning primary-interface cache replacing the old process-global index.
- `tests/web_audio_lifecycle.cpp`, the test-only friend declaration in
  `include/winapi/com.h`, CMake and the build script: controlled regression probe
  and reproducible test target; these are separate from the production callback.

The earlier visible edit list showing documents alone was not a complete account
of these Git changes; its UI cause is not established. The reviewed repository
diff supplies the actual locations. Artifact hashes match the tested build and
none of 1,318 project dependency entries for its 149 engine objects is newer than
the corresponding object. Later test-harness/configuration and documentation
edits do not alter that tested engine. Production symbols contain no test hooks.
The tested artifacts were kept intact while preparing the checkpoint titled
**Fix DirectSound lifecycle and validate consecutive races in Safari**.

## VirtualProtect priority review

`src/lib/winapi/kernel32.cpp` still returns TRUE from VirtualProtect without
changing/tracking permissions, validating its arguments or writing lpflOldProtect.
The [success/old-protection output contract](https://learn.microsoft.com/en-us/windows/win32/api/memoryapi/nf-memoryapi-virtualprotect)
is therefore violated independently of Emscripten's separate no-op mprotect syscall.

The demonstrated non-thunk consumer remains software-driver `sub_a62180` at
`0xa623c5`: PAGE_READONLY (2), an old-protection output slot, ignored return,
immediate jump to `0xa621c0` with no read of that output on the inspected path.
The active Glide driver does not import VirtualProtect. Binding/enumerating the
software module alone does not prove that this initializer executes, nor that
the game depends on hardware protection faults. No such dependency was observed
in this task. Other runtime/guest interfaces must not be assumed supported.

Keep it **A / P2**: confirmed API-contract defect, conditional/unproved impact on
the current Glide route. It should be corrected or made explicitly unsupported
before validating a route that relies on its permissions/output, especially the
software driver. It does **not** need to precede this confirmed active-audio fix
or unrelated supported-Glide tasks. A later narrow API/output/consumer test is
appropriate; pretending native page enforcement or inventing old permissions is
not. No VirtualProtect code was changed here.

## Required manual test

1. Reload **http://127.0.0.1:8001/nfs3hp.html** in an ordinary Safari window.
   Verify **nfs3-modern-audio-lifecycle-20261025T182652Z** in the page and log.
2. Start normally, enable audio if needed and check native menu navigation.
3. Complete a race manually, reach results, return to the menu and start a
   second race **without reloading**. Listen during each transition and the
   second race for unexpected repetition, missing sound, clicks or hangs.
4. Download the log before reloading. Report selected car/course/mode and which
   transitions passed or failed; compare with the older build only if useful.

The user has now supplied the two-session result documented above. Retain these
steps for future changed builds; each needs its own manual validation rather
than inheriting this build's result.
