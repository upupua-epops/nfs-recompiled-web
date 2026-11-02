# Glide3 race submission, shared context ownership and bounded diagnostics

Status: experimental preview only. Main functional URL, resources and user
IndexedDB saves remain untouched. The preview uses temporary MEMFS. No race or
menu navigation was automated; authorized Safari checks use Start, one normal
intro Escape, then observation of the automatic menu. Windows graphical parity
and audible quality are not established by these tests.

## User race evidence, separate from the automatic menu

User log: `nfs3-glide3-game-preview-20261031T012513Z-browser-log.txt`, SHA-256
`566af9004442776303850e2bf63497fd3fe208cd3b10985db039af824ec6f5c0`.
The user explicitly confirms that a race was started and that its final low
publication-rate segment is racing, **not** the automatic menu. The previous
24.03/s automatic-menu measurement must not be used as its direct baseline.
No complete race or disappearance of menu overlays was confirmed by this log.

The final complete five-second window ends at **01:40:36.737 UTC**:

| Counter / wall timer | Observed value |
| --- | ---: |
| Triangle requests / actual GL draw calls | 83,237 / 83,237 |
| Source bindings / state setter calls | 5,791 / 2,744 |
| Uploads / LFB front writes / readbacks / finishes | 0 / 0 / 0 / 0 |
| Clear / swap / publication requests | 56 / 56 / 56 |
| Instrumented GL entries | 2,186,491 |
| State / bind entries | 1,591,218 / 428,519 |
| Transfer / draw entries | 83,293 / 83,237 |
| Queries / other entries | 168 / 56 |
| SDL context acquisitions / releases | 61,290 / 61,289 |
| Native draw scopes / applied GL states | 61,177 / 61,177 |
| State reuse hits within those scopes | 22,060 |
| Context lease wall time / samples | 4,115.706 ms / 122,579 |
| Draw submission wall time | 397.010 ms |
| Glide dispatch wall time | 621.936 ms |
| Legacy synchronous proxy wait wall time | 3,772.750 ms |
| Publication request rate | 11.2/s |

Adjacent complete race windows have59 and57 publications/5s. The final download
snapshot has33 publications in approximately3.236s and must not be divided by5.
A preceding loading/transition window has4,162 publications/5s: these counters
are API submissions, **not** verified unique images seen by the compositor.
No GPU timer or monitor/compositor FPS is inferred.

`glRequests` counts the wrapped C GL entry calls in `gl_diagnostics.h`, including
state/uniform/bind/transfer and release-reset operations; it is not a count of
synchronous proxies or GPU work units. The exclusive categories above sum to
that total. The existing legacy proxy counter observes
`emscripten_async_run_in_main_thread` (also SDL/context work, not newer queues);
`proxyWait` times `emscripten_wait_for_call_v`. Lease, dispatch, draw, timer and
proxy durations overlap or nest; never sum them into a frame duration. Small
one-event window differences arise from concurrent per-counter exchanges.

Almost all acquisitions are the 61,177 native draw scopes, plus 113 other GPU
operations. The prior optimization retains ownership only inside each native
export and reapplies GPU state at its next entry. In this window that causes
61,177 full state applications despite only 2,744 setter calls and 5,791 source
bindings. The exact nine-export breakdown was not recorded in this old build;
the new aggregate `nativeQuad`, `nativeQuadMesh`, `nativeTri`, `nativeTriMesh`,
`nativeTriStrip`, `nativeTriFan`, `nativeLine`, `nativeLineMesh`, `nativeLineStrip`
counters resolve that question in the next user race without per-draw logs.

The old startup-file trace exhausts its bounded menu/generic reporting before
track load. It cannot establish the exact first racing presentation. Reads of
menu resources around 01:40:17 are transition evidence, not proof of race entry.
The known race-loop state word at 0x6fd3a0 can be zero in racing and is not a
reliable phase classifier by itself. The terminal complete windows are treated
as race evidence on the user's confirmation; mixed loading/transition windows
are excluded. No heuristic silently relabels them, and no manual markers are
needed or requested.

No upload rejection, source rejection, missing contract, assertion or preview
abort appears in the supplied retained log. It supports advancement beyond the
previous texture failure into the observed race, not exhaustive texture support.

## Demonstrated bridge redundancy and correction

The experimental DriverApp now holds a graphics lease across consecutive native
draw exports only while the **same real host thread and guest FS own the VM
execution lock**. It does not batch, defer or drop draw commands. Original
coordinates, CPU culling/depth conversion, texture formats, precision, shaders,
quality, draw distances, effects and game timing are unchanged.

Ownership ends before every VM unlock/unmark, including recursive unlocks,
normal thread retirement, or a non-draw GPU operation. Upload/replacement,
clear, LFB lock/unlock, grFinish, swap, open/close and shutdown retain their
individual checked paths. grFinish still waits for GPU completion; LFB retains
its actual surface/pitch/origin/readback/publication behavior. Pending draw
errors are checked at epoch retirement before a host renderer could consume
the shared context's GL error state.

Two optional shared-core hooks are inactive unless the experimental app installs
them: before execution release, and around Renderer setCurrent/clearCurrent.
A separate per-experimental-app SDL graphics mutex serializes borrowed Glide3
context access with the existing DirectDraw renderer. Ordering is explicit:

1. Guest draw: hold VM, take graphics mutex, acquire SDL context, draw.
2. Before VM release: validate pending drawing, invalidate cached state, release
   SDL context and graphics mutex, then unlock VM.
3. Host renderer: take graphics mutex around setCurrent through clearCurrent;
   release it **before** reacquiring the VM after an unlocked DirectDraw call.
4. A host renderer on the current guest thread ends that thread's lease before
   taking its own graphics interval. A foreign renderer waits without retaining
   the VM; a guest waiting for its graphics interval cannot prevent it releasing.

No graphics ownership spans a VM handoff; host thread/FS ownership assertions
and the existing exact-native CFG/ABI proof remain. The hooks are removed before
derived app members are destroyed. The main functional artifacts are not rebuilt
or replaced to test these shared changes.

Applied GPU state survives consecutive native exports inside one lease.
Comparison covers every GL-consumed field, fog table/color/mode, sampler state
and the actual selected texture object. Revision-only changes from identical
setters do not require another identical GL submission. Vertex layout and CPU
cull/depth processing still run for each primitive. New leases, host interop,
GPU boundaries, texture upload/replacement and teardown invalidate reuse.
Uploads keep their prior owned-copy/ordered-retirement semantics. No state is
assumed invariant across another thread or a resource mutation.

`?bridgeScope=export` is a temporary A/B control that restores export-scoped
ownership; it does not alter game settings or save a preference. Both policies
use the same value-state checks, graphics barrier, resolution and error policy.

## mprotect and bounded query diagnostics

There are 2,311 retained warning lines in the supplied download. That is not a
reliable syscall total: the launcher download deduplicates identical timestamped
lines and the log ring retains only a bounded history. The existing C++ counters
are the call evidence. In the final complete window there are 448 calls and zero
SDK failures, exactly four calls per 112 timer-thread dispatches. `runThread`
creates a guest FS mapping and guest stack mapping; construction and retirement
call `MemMap::protect` for both, accounting for this stable pattern. Other mapping
and allocation work also uses this helper during loading.

Source path: `src/lib/memmap.cpp::protect -> libc mprotect -> __syscall_mprotect`.
The installed SDK's `system/lib/libc/emscripten_syscall_stubs.c` reports the warning
and returns0 without enforcing host permissions. This is separate from translated
Win32 `VirtualProtect`, which still reports explicit failure and preserves its
output/error contract. Allocation ownership/range tracking is not protection.

No syscall result, errno behavior or protection guarantee is changed or invented.
The actual syscall still executes. The first warning and a bounded C++ diagnostic
record the real return and absence of enforcement. Only exact subsequent copies
of that warning are aggregated by the preview launcher into per-window/lifetime
`mprotectWarnings` / `mprotectWarningsTotal`; other errors remain unfiltered.
Existing `mprotectCalls` / `mprotectFailures` counters are retained. TMU min/max,
size and capability calls likewise retain first diagnostics, counters and explicit
opt-in detailed reporting; errors remain unconditional.

The old final window spends 0.600ms appending retained log records and 0.380ms in
five DOM updates. These are not the 4.116s lease wall time. Worker formatting and
message transfer are not fully represented by DOM timers; logging is not declared
the sole slowdown or free. The known warning and query aggregation improves
log retention independently of the demonstrated graphics ownership redundancy.

## Tests, builds and remaining overlay defect

The CPU suite has 74 passing tests, including equality checks for every consumed
GPU input and repeated setters. Node launcher tests verify exact warning matching,
first-message preservation, 100 aggregated repetitions, window reset/lifetime
count, unrelated errors, temporary storage and diagnostic flag behavior.

The real SDL/guest-thread probe now forces parent/child/host-renderer interleaving
with semaphores, not sleeps. It covers recursive unlock, unmark, release before
VM handoff, a foreign host renderer retaining only the graphics gate, and release
of that gate before a guest can proceed. These are controlled logical graphics
leases with real threads/VM locks; they do not themselves create a GL context.

The separate GPU probe traverses actual THRASH exports: 32 individual draws with
identical setters produce one state application and 31 reuse hits. Texture
replacement then changes the image, clipping changes state, and prior red/new
blue GPU pixels remain correct. It uses an explicitly controlled pipeline lease,
not a claim to emulate actual integrated worker handoffs. Real borrowed-context
initialization/menu observations provide separate integration evidence.

The RGB565/ARGB1555/ARGB4444, fog, line, LFB, depth, clear/swap, texture reuse,
error-checkpoint and lifecycle GPU regressions remain required. The existing
clear and front-copy proofs cover only their observed frame. They do **not**
validate disappearance of the logo overlays. No additional screen clear, depth
change, blend approximation or renderer-quality reduction is introduced.
Current-frame geometry/transform/alpha/depth remains the unresolved direction;
state-cache pixel tests exclude only their controlled cases. Faster publication
must not be presented as a visual correction.

## Delivered preview and measurements

Delivered: **nfs3-glide3-game-preview-20261031T021540Z** at
<http://127.0.0.1:8001/glide3-game-preview/nfs3-glide3-game-preview-20261031T021540Z/nfs3hp.html>.
The launcher now describes manual experimental testing rather than incorrectly
instructing the user not to navigate or race. Automated permissions remain
Start/intro skip/automatic-menu observation only. Status says temporary session
without pretending to classify the current game phase.

The successful A/B measurement used **nfs3-glide3-game-preview-20261031T020101Z**.
After measuring, the handoff updates launcher wording/status and adds a separate
`graphicsGateWait` elapsed timer around the existing SDL mutex acquisition. It
includes uncontended call overhead, not just contention, and is not added to
nested lease/proxy timings. Drawing, shaders, GPU state comparison, resources,
ownership order and synchronization semantics are unchanged. The handoff's own
source/artifact manifest is verified separately; measurements below belong to
020101Z, not an invented successful default-policy run of the final identity.

A repeat on final **021540Z** reaches the automatic menu with the export-scoped
control and measures 26.27 requests/s over 15s (gate acquisition elapsed time about
0.141ms/publication). The default-policy repeat times out in WebDriver **before
Start**, after scratch discovery/coherence. The following attempt cannot create
a session: Safari reports that it is already paired with another WebDriver
session. No game-start request, game abort or new default-policy measurement is
recorded for that failed attempt; it is excluded. Safari's listener is a system
XPC service, not a verified project-owned server, and is not terminated. A
cleanup attempt times out without confirming a tab closed. The actual final
race/default-policy run remains for the user. This is not called a game crash.

Both A/B runs use Safari26.2, visible/focused automatic Game Setup, identical
640x480 backing and cold temporary default configuration. Start, one normal
Escape during proven MAD playback, two stable five-second warmup windows, then
three five-second measurement windows. No uploads, LFB front writes/readbacks,
finish, option changes or game input occur during measurement. No GPU probing
or detailed per-primitive logging is enabled. Both use the same build, resources,
error policy and graphics barrier; A restores export-scoped leases, B uses the
new VM-held leases. These are **menu-only** results, not the user's race.

| Per-publication measurement unless noted | Export-scoped control | VM-scoped reuse |
| --- | ---: | ---: |
| Observation duration | 15.000s | 15.001s |
| Publication requests | 398 | 960 |
| Publication requests/s | 26.53 | 64.00 |
| Requested triangles | 866.19 | 854.20 |
| Actual GL draws | 809.67 | 812.53 |
| Instrumented GL calls | 15,142.49 | 5,703.03 |
| Context acquisitions | 437.71 | 3.00 |
| Render epochs | 0 | 1.00 |
| State applications / reuse hits | 407.44 / 402.23 | 130.81 / 681.73 |
| Context acquire/release wall time | 29.906ms | 0.429ms |
| Draw submission wall time | 3.035ms | 1.310ms |
| Legacy synchronous proxy waits | 879.41 | 10.00 |
| Legacy proxy wait wall time | 27.284ms | 0.828ms |
| Error queries | 3.003 | 3.000 |

The animated menu is not a deterministic replay; geometry varies with time.
Actual accepted GL draws/publication are similar and are not reduced by this
change. Throughput improves about 2.41x in this short menu observation. Times
remain nested, and publications are not verified unique visible frames.
A preceding 30s-per-policy run of the same implementation, before adding only
per-export diagnostic counters, measured 27.03 to64.00 requests/s. Neither is
used to predict race speed or compared directly with the manual 11.2/s window.

The new type counters identify the automatic menu as dominated by native
`drawquad` (about418–425 calls/publication), not native `drawtri` or `drawtrimesh`.
This is a concrete next entry point for the separate logo investigation; it
cannot establish the old race's primitive distribution retrospectively.

Over the final 15s windows, launcher append costs are 0.060ms in both runs and
three DOM updates total 0.280ms. They record 3,190/7,680 mprotect warnings in
counters instead of printing thousands of copies. Only six ordinary log records
are received per measured interval. The syscall calls and their SDK return
behavior are unchanged. No physical protection is claimed. Repeated selector4
queries are the implemented 64-entry fog table count, not host memory/capacity
measurements; their values are retained while repeated diagnostic text is bounded.

One screenshot of 020101Z is taken **after** B's timing interval. It still shows repeated
ITALDESIGN/Mercedes-Benz logo silhouettes and overlay artifacts at the increased
publication rate. This confirms the defect remains independently reproducible;
it is not declared fixed by faster submission. No repeated screenshots or
interactive menu exploration were performed. Clear/front-copy proofs are still
limited to their earlier observed frame, not generalized to all rendering.

Final GPU build **nfs-glide3-gate-timing-20261031T021559Z** passes ten standalone
scenarios with boundary error checks and six with strict primitive checks.
Retained RGB565 40, ARGB1555 29, ARGB4444 42, fog 15, line 19 and fixture 29 pixel
oracles pass, as do real native initialization, LFB/depth/lifecycle, overwritten
TMU reuse, menu-like multi-frame clear/alpha and deliberate GL error rejection.
Native mesh type counters are also checked on literal and exported-token entries.
Eight Node/WASM loader/ABI/TLS/lifecycle/catalog/expected-failure cases and five
runtime probes (thread ordering, DirectInput initialization, Modern APIs/resources,
memory protection, configuration) pass. Earlier pending CRT fatal diagnostics
are retained; no new instruction, texture format or graphics capability is added.

Ignored evidence is under `local/glide3-feasibility/`: `race-log-windows.json`,
`race-bridge-*-tests/build/stage` logs, `race-bridge-http.json`, GPU context logs,
and `menu-query-comparison/delivered-epoch-menu-{export,serialized}.{json,log}`
with `race-bridge-delivered-comparison.json`. No source assets, binaries, logs or
screenshots were added to Git. The main four artifact hashes remain unchanged. The final default-policy browser execution remains pending as described above.

## Changed files and the next manual check

Experimental runtime: `serialized_bridge.h` (new), `runtime_api.h`,
`native_draw_scopes.h`, `draw_contract.h`, `draw_pipeline.h`, `diagnostics.h`,
`game_preview.cpp`, `game_preview.html`. Shared opt-in hooks:
`include/lib/winapp.h`, `src/lib/winapp.cpp`, `src/lib/renderer.cpp`.
First protection diagnostic: `src/lib/memmap.cpp`.

Tests/tools: `serialized_state_probe.h` (new), `dispatch_scope_probe.h`,
`loader_harness.cpp`, `preview.html`, `tests/glide3_state_reuse.cpp` (new),
`tests/web_glide3_threads.cpp`, `tests/test_modern_glide3.py`,
`tests/glide3_temporary_launcher.cjs`, `scripts/check-modern-glide3-preview.py`,
`scripts/measure-glide3-menu.py`; this report and active/manual-validation links.
No generated C++/JS/WASM is manually edited. All pre-existing pending work is
preserved, including untracked experimental sources. No commits, push or tool
installation occur.

User check: open the delivered preview, verify its ID/Temporary session, Start
and skip the intro normally. Repeat roughly 30 real seconds of the prior race
with the same car, track, camera, resolution and graphic settings. Download the
log **while still in the race**, or immediately at the first failure. Report
those settings and responsiveness/visual symptoms; a full race, markers and a
separate generic menu performance test are unnecessary. The new counters can
then be assessed against matching race windows. Race performance/handovers and
visual correctness remain pending this evidence.

The separate `graphicsGateWait` field exists so a future race can expose waiting for the host-renderer mutex instead of hiding it outside `contextLease`. It is an elapsed acquisition-call timer, not a GPU timer or proof of contention.

## Subsequent user race (October31)

The user has now run021540Z manually and supplied its log/screenshot. This
supersedes the pending final-build execution note above. Fluidity improved, but
perceived speed and four distinct raster defects require further diagnosis;
there is no new completed-race or correctness claim. The
[passive race clock and raster report](modern-glide3-race-clock-and-raster.md)
keeps those issues separate and retains this increment's ownership guarantees.
