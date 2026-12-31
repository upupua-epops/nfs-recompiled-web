# Modern functional audit after the stable-runtime checkpoint

Follow-up: [DirectSound lifecycle diagnostics](directsound-lifecycle-diagnostics.md)
records the subsequent controlled S2 reproduction and scoped correction. The
original audit findings and evidence below are preserved as their earlier state.
The later [window geometry investigation](window-geometry-diagnostics.md) records
the controlled W1 reproduction and correction after the DirectSound checkpoint.
The subsequent [VirtualProtect contract correction](virtual-protect-contract.md)
replaces M2's fake success with validated explicit failure. It does not implement
native/guest permission enforcement or validate the software renderer.
The later [local-storage implementation](local-storage.md) addresses F1 for an
explicit verified whitelist. The historical MEMFS-only finding below is retained
as the audit's earlier state; PRH history and broader save-mode coverage are not
silently declared persistent or validated.
The [storage/Audio regression investigation](storage-regression-diagnostics.md)
records the user's failed first persistence test, the missing translated callback
and missing write on name OK, their scoped corrections and the new validation
boundary. The audit's earlier successful race does not validate these new menus
or persistent settings.

Audit date: 2026-10-25. This is an analysis/documentation phase. No engine,
translator, launcher, resource, timing or rendering behavior was changed. No
performance optimization or FPS investigation was performed, and no new build
was produced. Modern remains the only active target at
**http://127.0.0.1:8001/nfs3hp.html**.

## Checkpoint and evidence boundary

Checkpoint **63106b4bd8e6b7d9af1b64206e91c7caa914823e**:
**Stabilize Modern Patch web runtime and implement snapshot audio**.
Branch `port-web`, exact origin `https://github.com/upupua-epops/nfs-recompiled-web.git`.
The normal push succeeded; a subsequent remote-head query returned this same
hash. Sources, generators, configuration, tests and documentation were reviewed;
game/patch data, local references, builds and logs were excluded. The audit
changes following that checkpoint were initially left uncommitted; later
checkpoints are recorded in [active development](modern-active-development.md).

The user manually tested **nfs3-modern-perf-20261025T142100Z** in Safari 26.2:
one race completed, a second race started and remained stationary, more than ten
minutes without an observed crash, hang or audible problem. The report supplies
no exact car, course, mode, laps or audio settings. It validates only that session
and its configurations. Automation did not finish a race. Counters do not establish
audible correctness, and the snapshot sound was not specifically reported tested.

The supplied log was read from
`$USER_HOME/Downloads/nfs3-modern-perf-20261025T142100Z-browser-log.txt`:
682,904 bytes, SHA-256
`c34f0d10584ca27623d03d882d3e6183f9ddf3ab1833a91872a788e1f22b1a4d`.
The user-designated attachment contained the request; the log itself was treated
as evidence, not instructions. Copies and read-only audit results are ignored in
`local/modern-functional-audit-9g_jea4e/`.

The log has 259 lines, from 14:55:36.308Z to 15:05:52.611Z (616.303 seconds).
Game Start is at 14:55:51.321Z; the last entry is 601.290 seconds later. Page,
server/header, WASM and worker identify the same build; isolation is enabled.
There are no recorded assertion failures, unsupported-instruction traps,
uncaught exceptions, stack overflows or failed asynchronous proxies. Absence
from this log is not proof of universal compatibility.

## Resources: reuse of the previous analysis, verified for Modern

The historical [base-resource analysis](manual-log-analysis.md) remains useful,
but its message count, menu files and configuration initializer cannot simply be
transferred to Modern. This log has **39 failed opens / 36 distinct paths**, not
40 / 37. All 39 match the summed `fileErrors` counters. There is **no failed
`temp.mus` open** in this session. The four additional `ERROR` lines concern
SetWindowPos, not missing files.

Read-only checks found:

- All **972 staged assets / 478,688,189 bytes** match the asset manifest by
  size and SHA-256. The actual packaged MEMFS assets pass the same verification
  through `check-web-build.cjs`, without invoking game main.
- All **85 patch-input fingerprints**, **61 staged overlay files** and the
  preserved base-manifest fingerprint match `modern-layer.json`. The Modern PE
  and the three original translated DLL fingerprints match `modern-layout.json`.
  No reference input was modified. Integrity does not establish functional
  coverage of all assets or game configurations.
- None of the 36 failed paths exists as a loose file in the original CD tree,
  patch extraction or current staging, including case-insensitive searches.
  Changing case or swapping separators cannot supply these missing loose files.
- All 16 staged CAR.VIV archives are byte-identical to the originals. Therefore
  the previously verified BIGF/BIG4 directories still apply: each contains
  `fedata.eng` and geometry `car.fce`; none contains `car.fec`. Original English,
  British, French, German, Italian, Spanish and Swedish metadata are available.
- Modern replaces PSHUD.MNU and PSHUD1P.MNU; their staged hashes match the patch,
  not the base. The dangling references survive in these replacement files:
  PSHUD lines 301/312 and PSHUD1P lines 287/298, under HideMe5/HideMe6 buttons.

### Important Modern configuration difference

`install.win` remains intact with its 27 reconstructed entries, including both
text roots. However, **the inspected Modern startup does not use the original
install.win parser to build its paths**. At `0x4a3e3f/44/49`, initialization calls:

1. `sub_4a6e10`: constructs the INI filename from GetModuleFileNameA, checks it
   with `sub_4f91ec`, and falls back to `nfs3.ini`.
2. `sub_4a6e68`: reads NFS3/Language, validates against its six-language table and
   falls back to English.
3. `sub_4a6ec4`: copies 22 NUL-terminated path strings from PE `0x53f42c` to
   `0x7a27b4` in 128-byte slots; appends the selected speech language and checks
   that directory, falling back to English if absent.

Verified consumer roots include cars `0x7a28b4`, menus `0x7a2d34`, both text
roots `0x7a2e34/0x7a2eb4`, save `0x7a2f34`, config `0x7a3034` and tracks
`0x7a27b4`. They agree with the observed paths and existing resources. The static
tutor root is absent in the references and staging; no failed tutor request is
recorded and its functional applicability is undetermined. Do not fabricate it.
The full path-table metadata is in the ignored audit directory.

The existing Node package check verifies install.win contents and baseline
files, **not execution of these Modern initializers**. Its configuration result
must be interpreted with that coverage limit; a focused Modern-path initializer
probe would add useful functional coverage without changing the game.

### Failed-open consumers

Addresses below were checked in the current translation against the pinned
Modern executable. File names refer to generated sources under ignored
`build/modern-active/disassembly_modern/`, not files to edit manually.

| Path below /game | Count | Evidence and behavior when absent |
| --- | ---: | --- |
| gamedata/carmodel/&lt;car&gt;/fedata.eng | 16 | `sub_439d90`, nfs3hp.10.cpp: the loose-open/archive fallback prefix is unchanged from the original through the missing-open branch at `0x439eda`. It opens CAR.VIV with `sub_43b830` and finds the member through `sub_43b9d0`. Later Modern changes beginning at `0x43a20e` do not replace this fallback. Loose override is optional; the archive/member is necessary and present. |
| gamedata/carmodel/&lt;car&gt;/car.fec | 16 | `sub_43b680/43b740`, nfs3hp.10.cpp, byte-identical routines: missing read returns at `0x43b7d8`, retaining loaded metadata. Writers `sub_43b7f0/43b4f0` also remain identical; version 1 sidecar stores two metadata fields. This is generated/override metadata, not missing car.fce geometry. A writer exists; this log does not prove that it ran. |
| fedata/config/config.dat | 1 | Modern `sub_472980`, nfs3hp.20.cpp, probes via `sub_4e0e60`; missing handle branches `0x472a03 -> 0x472acd -> sub_472404` (defaults), followed by `sub_4723f0`. The latter now copies 12 bytes from `0x55e8a0`, so the old description of it alone as the defaults initializer does not apply. `sub_472820` retains a guarded 0x20f0-byte writer through `sub_4eeae0`; a fresh MEMFS need not contain this file. PLATCFG.DAT is present and is a different file. |
| gamedata/tracks/trk000/start.dat | 2 | `sub_42bb80`, nfs3hp.7.cpp, byte-identical to original: optional override; absent branch at `0x42bc1e` computes 12 starting-position triples through `sub_42ba00` into `0x5ef9b8`. No dummy file is required. |
| fedata/menus/ps2p1c1r.mnu | 2 | `sub_449510`, nfs3hp.14.cpp, traverses nextmenu dependencies. Modern changes the root operand at `0x4495ff` to its menu-path buffer. A missing open still skips parsing at `0x449685 -> 0x449859`. Patch HUD data contains the reference, but no such loose definition exists. No alternative-filename lookup occurs at this branch. |
| fedata/menus/ps2p1r1c.mnu | 2 | Same loader and missing-file branch; the other HideMe reference in the Modern HUD files. Existing `...2r` / `...2c` menus are not evidence that copying or renaming them is correct. Preload is tolerated; activation in other UI configurations has not been established. |

The car directories are amd7, corv, cout, diab, elni, f355, fm50, jxjr, jxk8,
knoc, lcop, merc, peln, scig, sl60 and vcop. The file bridge in
`src/lib/sdl-backend/file.cpp` preserves the existing drive/install-root mapping,
slash normalization and case-insensitive component resolution. The unchanged
nonfatal probe `sub_4e0e60` temporarily clears/restores fatal-report flag
`0x56440c`, opens and closes the file, and returns presence. The lower-level
bridge nevertheless labels every failed fopen as ERROR. That diagnostic loses
required-vs-probe context; it does not justify suppressing all failed opens.

`temp.mus` remains a generated music scratch/cleanup path in the previously
traced routines, but no new observation here requires reinvestigating it. Do not
import the old session's missing-open event into this one. No observed group is
demonstrated to be a required loose resource omitted by this package.

## APIs with demonstrated consumers

### Windows and geometry

The four observed SetWindowPos calls occur at 14:55:51.422Z, 14:56:15.487Z,
15:00:07.650Z and 15:00:48.003Z. All request handle 0x2001d, insertion handle 0,
x=80, y=60, width=640, height=480, flags=0x14. The runtime returns FALSE and
ERROR_NOT_SUPPORTED (50), logging the actual arguments; it does not claim success.

Pinned PE `sub_4cdb10` calls it at `0x4cdb64`, then immediately overwrites EAX;
the return is ignored. A second static consumer, `sub_4ec870` at `0x4ecc84`,
also pushes flags 0x14 and ignores the result. Import thunk `0x533c10` is not an
additional logical consumer. This log lacks caller-PC attribution, so it cannot
assign each of the four identical calls to one of those sites.

Flags 0x14 mean NOZORDER | NOACTIVATE. They **do not** contain NOMOVE or NOSIZE;
the caller requests a size as well as a position. Win32 expects a nonzero return
only if the operation succeeds. See the
[SetWindowPos contract](https://learn.microsoft.com/en-us/windows/win32/api/winuser/nf-winuser-setwindowpos).
The browser cannot reproduce native desktop placement/Z-order. A future supported
subset must distinguish guest client size, SDL window size, canvas backing size
and display scaling, returning explicit failure for unsupported operations.

`GetClientRect` currently returns fixed 800x600 without validating the handle
(`user32.cpp:258`). It is consumed immediately after SetWindowPos at
`0x4cdb76/0x4ecc9a`, and at `0x4ccf72/0x4cd535`, among others. The log shows a
canvas backing size of 800x800 after SDL window creation; that alone does not
determine guest client geometry or demonstrate a visual defect. Fixed geometry
and an ignored resize are an evidenced compatibility risk for untested sizes
and transitions. They are not proof that the successful session was rendered
incorrectly. Any later correction is a functional-contract task, not an FPS task.

### Snapshot sound and other audio

PlaySoundA is **partially implemented**, not absent. Modern's screenshot path
calls `sub_4f1fb0` from `0x4c44a7`; the import call at `0x4f1fc0` passes flags
7 (ASYNC | NODEFAULT | MEMORY), module 0 and a resident type-10 PE resource.
The name is SNAP.WAV; payload `0xa51400` is a 3,240-byte WAVE with 3,196 PCM
bytes: mono, signed 16-bit, 16 kHz, 1,598 samples. Import thunk `0x533e80` is
not a second sound use.

`src/lib/winapi/playsound.cpp` bounds-checks RIFF/chunks/PCM, accepts that resident
memory mode, synchronously copies samples into an SDL-owned queued stream,
replaces only the previous PlaySound-owned stream, and implements null/flags-0
stop. The app owns the stream resource. It returns TRUE only after successful
queueing/start (or supported stop); rejected input/SDL failures remain FALSE
with diagnostics. Files, aliases, resource IDs, other modules/arbitrary guest
memory, synchronous/loop/NOSTOP modes are unsupported. No demonstrated additional
consumer requires those modes. SDL stream consumption does not prove audibility.

The staged INI has ScreenshoterEnabled=0; the manual log has no PlaySoundA
queue event. Thus general game audio was heard successfully by the user, but
that report does not establish snapshot-sound playback. The existing ownership,
replacement, stop and real-resource probes pass with a dummy audio device.

**Separate DirectSound lifecycle risk:** `AudioDevice::play/stop` in
`src/lib/sdl-backend/audio.cpp:34/41` modify `m_playingBuffers` without a common
lock; `audioCallback22050` at line 49 iterates it. `AudioBuffer::unlock` locks the
stream, but membership changes and cursor getters do not. Eacsnd contains actual
buffer Play calls (`0xa54657`, `0xa54c51`, vtable offset 0x30) and Stop
(`0xa551fc`, offset 0x48). They reach the registered DirectSoundBuffer wrappers;
the VM execution lock does not protect this audio callback. Installed SDL 3.4.2
`SDL_emscriptenaudio.c:259..295` runs the playback callback on the browser main
thread, while game calls run on the worker. SDL documents callback serialization
through the [stream lock](https://wiki.libsdl.org/SDL3/SDL_LockAudioStream).

Consequently concurrent vector mutation/iteration is possible; repeated Play
also appends the same pointer without a membership check. No interleaving,
duplicate playback, crash or audible defect was captured in the supplied run.
This is a source-supported risk, not a claim that the user's audio was broken.
Stream/device locking order must be tested before choosing a fix: blindly holding
a stream lock while pausing the device can introduce an inverse-lock deadlock.
Other DSound branches remain limited: eacsnd `0xa55174` has a real conditional
SetCurrentPosition call into an explicit assertion. Its execution in this session
was not demonstrated; broad DSound compatibility must not be inferred.

### Other reviewed subsets

| Area | Demonstrated consumer and actual boundary |
| --- | --- |
| Modules/exports | Log shows missing KERNEL32.DLL; Modern wrapper `0x4f1ed4` checks NULL before optional SetDllDirectoryA lookup. Missing dynamic system module is an expected unavailable optional facility, not a missing packaged DLL. Explicit staged eacsnd/webglide2/softtri bindings succeed. GetProcAddress validates module handles and names; missing names/unsupported ordinals return NULL with errors. No missing required export is recorded. |
| Files/directories | `GetFileAttributesA` uses the existing resolver and stat: directory 0x10, normal file 0x80, readonly bit 1, INVALID_FILE_ATTRIBUTES on failure and distinct Win32 errors. Modern validator `0x4a3984 -> 0x4f916c` needs genuine directories. Log and negative/positive API probes support this subset. Full NTFS metadata is not supplied or required by these observed checks. |
| INI/resources/heap | Modern profile readers and resident PE resource lookup have bounded subset implementations; checked owned heap operations support the demonstrated flags. Existing real-PE/invalid-input/heap tests pass. This does not provide Unicode profiles, arbitrary DLL resources, registry redirection or allocation SEH. No new observed caller establishes a need for those omitted modes. |
| Timers/callbacks | The earlier blocked-worker timer problem is fixed by the dedicated scheduler, not by changing game time. One-shot callbacks enter the VM with its execution lock; cancellation uses shared state; app destruction cancels and joins before freeing resources. The current blocked-caller/chaining/cancel/shutdown/restart probe passes. No new timer failure is recorded; this audit changes no deadlines or callback code. |
| Input | SDL_StartTextInput succeeds in the log. SDL text events provide WM_CHAR separately from key navigation; the earlier name-input correction remains. The prior manual name test is distinct from this session's race report; the log does not contain text-edit traces or prove every locale/focus scenario. There is no demonstrated new input failure. |
| Drivers | Active derived INI selects webglide2: translated original Glide 2 driver over existing WebGL2. Exact original eacsnd/softtria/voodoo2a hashes are verified, not substituted with patch Glide 3 DLLs. The software driver is present but not the observed racing route. No additional texture package is installed; other driver modes are not validated merely because resources exist. |

## Memory protections: host syscall versus guest contract

`src/lib/memmap.cpp` is the protection caller. It mmaps simulated guest storage
with PROT_NONE, requests PROT_READ | PROT_WRITE (3) for the block map, loaded
sections and allocations, then PROT_NONE (0) for freed blocks. It aligns to
4 KiB and retains the real return-value assertion/failure counter. It does not
request PROT_EXEC; recompiled guest functions are compiled C++, not executable
x86 bytes in this mapping. Current callers do not request read-only sections.

The installed **Emscripten 6.0.13** implementation is in
`system/lib/libc/emscripten_syscall_stubs.c:139`: `__syscall_mprotect` reports an
unsupported syscall and returns 0 without applying page protection. Musl's
`src/mman/mprotect.c` only rounds the range and invokes that syscall. This is a
C SDK stub, not an implemented protection service in libsyscall.js. Across the
125 supplied snapshots, runtime counters sum to 307,858 requests and zero
reported syscall failures. Those are return/failure observations, **not evidence
of effective permissions**. The launcher prints the first known warning and
counts later identical ones; unexpected/fatal errors are still preserved.

Wasm linear-memory bounds checks do not supply Unix page read/write permissions,
freed-block traps, guest segment permissions or guest SEH. MemMap's allocator
bookkeeping still prevents overlapping live allocations and handles checked
allocation exhaustion, but translated memory accesses do not check every guest
allocation boundary. A stale pointer into a freed guest block therefore need
not trap. No supplied observation identifies such an access, protection-triggered
game callback or required self-modifying-code path. Lack of native page protection
is an isolation/debugging limitation, not evidence that this race was incorrect.

There is a **separate existing API defect**: `kernel32.cpp:1314` VirtualProtect
unconditionally returns TRUE and does not fill lpflOldProtect. Static import/call
inspection finds a real consumer in the software driver, which is not the
observed racing route,
`softtria::sub_a62180` at `0xa623c5`: requests PAGE_READONLY (2), supplies an old-
protection output slot, ignores the result and returns to `0xa621c0`. The output
is not read on that immediate path. The active Glide driver has no such import.
Binding or enumerating the software module does not establish whether this
initializer ran; this log does not trace the API call.
Therefore this fake API success is confirmed, but a failure of the tested Modern
route due to it is not. A later focused contract task should model the necessary
guest semantics or return a diagnostic failure; this audit does neither. Do not
confuse that API with the SDK mprotect stub or claim native enforcement.

## The 60 remaining CRT sites

**Current disposition: deferred.** Keep all inventory/evidence, tests and fatal
diagnostics. No segment, x87 or interrupt implementation is active. Unsupported
instructions in another port do not prove unreachability. Reopen a specific
route only after a reproducible failure demonstrates it is required. The CRT
priorities below describe historical analysis, superseded by this deferral.

The graphics baseline is [the graphics audit](modern-graphics-audit.md).
It separates observed menu dimensions and offered modes from unmeasured race
geometry, and executable improvements from unsupported driver features such as
fog. The subsequent [launcher fullscreen build](fullscreen-launcher.md) received
user confirmation of entry/exit and image appearance in Safari; a completed race
and exact Escape/menu interaction were not established for this artifact.
No game/browser automation is currently permitted.
The audit itself did not implement fullscreen, HD or widescreen.

Follow-up after persistence checkpoint `021d9e9`:
[the scoped CRT review](modern-crt-review.md) verifies all 128 dispatch slots,
32 software-vector-6 sites and four immediate-selector calls. Those calls select
15, not an INT entry. It prioritizes the normal-math `4ff624` save/restore pair
and documents its architectural-state dependency. No new instruction support,
data reclassification or global unreachability claim was made; 60 remain pending.

Re-ran `audit-modern-translation.py` against the pinned PE/DLL bytes and the
fingerprinted generated source set, then `classify-modern-crt.py`. The result is
**identical** to [modern-crt-inventory.json](modern-crt-inventory.json): all
addresses/instructions/functions are retained; **0 resolved, 60 pending, 0 data
reclassifications**. All are valid instructions at the inspected code sites;
dynamic reachability remains unproven. No NOP, destination removal or instruction
implementation was introduced. The explicit address/mnemonic fatal diagnostics
remain in the generated code.

| Family | Functions/subsystems and known callers | Semantics, consequence, priority and possible test |
| --- | --- | --- |
| LES: 18 | Formatting `sub_4fe1d0` (3), scanner helpers `50ca48/50cb30/50cc88/50cd2c/50ce18/50d0f0` (6); eacsnd `a55264`, softtria `a95770`, voodoo2a `aa9f90` (3 each). Direct outer callers include `4df674/4ff014`, scanner `50c650`, eacsnd `a55234`, softtria `a94c44/a95044`, Glide `aa88a4`. | Normal formatting/scanning routines are referenced, but far-pointer branches depend on format flags (e.g. BL bit 0x80 or scanner bit 4); near branches exist. Requires loading selector and offset plus segment base/limit/exception semantics, not MOV alone. Execution currently terminates explicitly. Medium conditional severity, P2: first verify actual format arguments; technical near/far guest fixtures and selector failures, then manual relevant UI. |
| FNSAVE: 5 / FRSTOR: 5 | Executable helpers `4ff590/4ff598`, combined helper `4ff624`; DLL pairs `a55fae/a55fb3`, `a96950/a96958`, `aa94b0/aa94b8`. Startup `4ff59c` conditionally installs executable save/restore pointers; DLLs have analogous pointer references. Game math wrappers `4e06c4/4e06d9` directly call `4ff624` at `4e06d3/4e06e8` only if byte `0x567858` mask 1 is set; otherwise use FPATAN. | A normal-use conditional math fallback, not proven dead startup code. 32-bit save image is 108 bytes, including environment/tags/pointers/opcode/80-bit registers; FNSAVE resets state, FRSTOR restores it with architectural exception behavior. Current simplified FPU state cannot be memcpy'd as that image. Both remain fatal if reached. High conditional severity, P2, first CRT priority: trace actual fallback/installation conditions; then technical architectural state fixtures and manual math/gameplay coverage. |
| INT 6: 32 | Sixteen slots in `sub_526aeb`, sixteen in Glide `sub_aa827f`. Executable callers `51f320` at `51f3b6/51f3ef` and `523332` at `52340c`; Glide caller `aa78a2` at `aa797c`. | Valid software interrupts in division-dispatch tables, including ADD ESP before INT. Not padding or an ordinary arithmetic instruction. Requires guest interrupt/exception delivery and stack/flags semantics, absent here; current execution is explicitly fatal. High conditional severity, P2: analyze selector inputs/exception entries first, then table-driven branch/stack fixtures. No blanket interrupt dispatcher or fallthrough is justified by these references. |

Additional evidence: startup pointer installation is guarded by `0x5644c1`.
Unchanged math-test routine `sub_51f2a0` performs a division/multiply/subtract
test and can OR bit 1 into `0x567858`; its constants are consistent with a legacy
FDIV check, but that interpretation is not dynamic evidence of the flag state.
The input bytes for both flags are zero; startup can change them. No flags were
forced and no supported path was declared from link success. The historical
[stack-loop diagnosis](modern-race-stack-diagnostics.md) remains applicable and
is not reopened: the proven local-jump merge fix is fingerprinted in this build.

## Persistence, session lifecycle and diagnostic labels

The launcher preloads MEMFS and creates save/speeds/stats directories. It mounts
no IDBFS and calls no syncfs; no persistence bridge exists. Runtime-created
configuration, player/save data, FEC sidecars and new records/history are lost
on reload, as are scratch files. Bundled baseline files return. This is a port
limitation, distinct from the game's normal defaults when config.dat is absent;
the presence of a writer does not prove every save operation was exercised.

Within one page session, writes and resources can survive menu/race transitions.
The user's completed race followed by a second stationary race is direct manual
evidence for one such cycle. Four repeated SetWindowPos requests use the same
handle; repeated start/menu reads are compatible with that report but do not
independently prove exact state boundaries or detect all retained resources.
Timers shut down at app destruction, not at each race exit. PlaySound owns at
most one replacement stream. DirectSound resource lifetime and callback/list
ownership need targeted testing (risk above); no progressively worsening symptom
is reported. The older one-time RACE-to-selection return remains unexplained.
Neither cache, empty name nor missing files are established causes; this run
does not reproduce it.

All 125 existing diagnostic samples are labeled **3 startup / 122 intro**. Start
in `web/shell.html` marks intro once; `web/performance.js` retains that value
until an explicit manual mark. These are manual/sticky annotations, not an engine
phase detector. This session has only the initial intro marker. Do not use it
to infer an intro throughout the race or to derive FPS recommendations. A later
diagnostic-only task could separate manual marker/source/time from verified
engine state; nothing was changed here.

## Issue register

Categories: **A** confirmed error; **B** evidenced potential risk; **C** necessary
missing feature; **D** expected behavior; **E** undetermined. Severity refers to
possible functional impact; priority is independent: P1 next focused work, P2
follow-up, P3 retain/check when relevant. No P0 blocker is established by this run.
Every location below is detailed in the sections above.

| ID / category | Evidence, facts versus uncertainty; affected feature | Severity / priority | Proposed later action; required test and owner |
| --- | --- | --- | --- |
| R1 / D | 16 loose fedata.eng failures, unchanged archive branch, all 16 unchanged archives contain English metadata. No missing archive shown. Car metadata. | Low / P3 | Keep fallback and diagnostics; developer negative loose/positive VIV fixture, user checks another car when extending coverage. |
| R2 / D | 16 car.fec failures; identical reader tolerates absence, writer exists. This run does not prove a write. Car sidecar. | Low / P3 | Keep generated-file semantics; developer read/write roundtrip, user confirms edited metadata if exercising that feature. Durability is P1 below. |
| R3 / D | config.dat absent on fresh MEMFS; Modern branches to 472404 defaults. Writer present, PLATCFG.DAT intact. Settings. | Low / P3 | Preserve defaults/invalid-file handling; developer Modern loader/writer fixture, user setting test. Do not invent config.dat. |
| R4 / D | Two start.dat misses, verified computed 12-position fallback. Other start configurations untested. Starting grid. | Low / P3 | Preserve fallback; developer fixture for missing/present override, user starts another configuration. |
| R5 / B | Four dangling HUD menu preloads tolerated; patch files really contain absent names, with no loader alias. Activation consequences unknown. Other HUD/UI configurations. | Moderate conditional / P2 | Trace HideMe5/6 visibility/activation before changing data; developer bounded menu-dependency test, user verifies relevant supported single-player HUD menus. No multiplayer implementation. |
| A1 / A | File bridge labels known nonfatal probes ERROR without disposition/caller context; 35 of 39 messages have established override/generated fallback, four are HUD preloads. This is diagnostic conflation, not 39 proven broken resources. | Low / P2 | Add targeted caller/disposition/error context before any severity adjustment; developer fixture must still expose a required-file failure. No global suppression. |
| W1 / B | Four genuine unsupported SetWindowPos calls; known callers ignore return; fixed GetClientRect and canvas/client size distinctions unresolved. Window/resolution/menu transitions. | Moderate conditional / P2 | Test actual client geometry and caller state before a minimal supported subset; developer invalid-handle/flags/size tests, user checks supported sizes and menu→race→menu. Native placement stays explicitly unsupported. |
| S1 / D | Observed PlaySound subset implemented/tested technically; screenshot disabled and no queue event in this log. Other modes lack demonstrated need. Snapshot audio. | Low / P3 | Keep explicit subset/errors. Developer real-resource ownership/replacement probe; user audible snapshot test only with a later supported capture-path task. General audio success does not validate SNAP.WAV. |
| S2 / B | Worker Play/Stop mutates callback vector without common lock; main-thread callback traverses it; real eacsnd consumers exist. Actual collision/duplicate entry not captured. Audio and repeated-session stability. | High conditional / P1 | Reproduce lifecycle interleavings and duplicate Play in a technical probe first; choose safe lock/ownership ordering only in a subsequent correction task. Developer concurrency/lifetime assertions; user repeated transitions and listening, not counters alone. |
| S3 / B | Eacsnd conditional SetCurrentPosition consumer 0xa55174 reaches an explicitly unsupported method if taken. No such trap observed. Alternative audio paths. | Moderate conditional / P2 | Trace its gating/actual arguments before implementation; developer targeted consumer fixture, user exercises only supported audio settings. Do not broaden all DSound blindly. |
| L1 / D | Optional KERNEL32.DLL lookup fails honestly and is guarded; required staged driver bindings succeed, no missing export recorded. Startup/modules. | Low / P3 | Keep failures/explicit bindings; developer existing missing/loaded/export probes. No arbitrary DLL execution or ordinal implementation without consumer evidence. |
| M1 / B | SDK mprotect no-op, with zero reported failures; allocator checks remain, protection-based detection absent. No demonstrated functional dependence on native traps. Memory safety diagnostics. | High conditional / P2 | Document limits; if a concrete invalid access appears, reproduce it with guest-boundary/ownership checks in a later task. Developer controlled invalid-access test; never claim hardware permissions or fix by returning artificial success. |
| M2 / A | VirtualProtect returns TRUE without old-protection output; actual software-driver consumer requests readonly and ignores return. Software is not the observed racing route; initializer execution and current race impact unproved. Software-driver API contract. | Moderate conditional / P2 | Focused contract test, then honest supported guest bookkeeping or explicit failure; developer verifies return/output/error and consumer fallback. No native protection claim or driver-mode expansion. |
| C1 / B | 18 valid LES sites, normal CRT callers but far-format branch not observed. Formatting/scanning. | Moderate conditional / P2 | Verify formats and selector semantics first; developer fixtures and user relevant UI test. No MOV replacement. |
| C2 / B | Ten save/restore sites include conditionally called game-math helper. Flag reachability unproved; full architectural state missing. Conditional math/CRT. | High conditional / P2 | Trace actual installation/fallback conditions; developer state-image/reset/restore fixtures before implementation, user later gameplay. No copying simplified FPU struct. |
| C3 / B | 32 actual INT 6 table sites and callers; interrupt entries' selection unknown. Division/exception path. | High conditional / P2 | Resolve dispatch selectors and guest exception contract; developer stack/table fixtures. Keep fatal diagnostics, never delete slots. |
| F1 / C | MEMFS only, no persistent mount/sync. Changes disappear on page reload. Player settings/saves/new records. | Moderate / P1 | Add narrowly scoped configuration persistence first in a separate task, with explicit load/write-failure handling and baseline migration; developer isolated browser storage roundtrip, user change→reload check. Broader saves follow separately. |
| D1 / A | Sticky intro label continues through the manually reported race; no engine-state provenance. Diagnostic interpretation. | Low / P3 | Later separate unmarked/manual/engine provenance with transition-level events; developer launcher test, user marks real transitions. No FPS work or per-frame tracing. |
| V1 / E | No car/course/mode/laps specified and no exact phase markers; tutor applicability and full HUD/audio/config coverage unknown. Broader compatibility. | Unknown / P3 | Extend a small user-recorded configuration matrix as features are tested. This is a coverage limit, not an invented defect or automated completed race. |

## Checks actually executed and build coherence

Before the checkpoint: eight translator fixture tests; Modern API/real-PE/heap
probe; PlaySound ownership/replacement/stop/real-resource probe; launcher stale-ID
and worker-error simulation; actual packaged-asset verification; git diff checks.
All passed. The PlaySound device in Node is dummy, not audible validation.
The source/dependency review identified the tested engine state before committing;
the audit did not rebuild or replace those artifacts.

During the audit:

- All staged and packaged asset/hash checks, overlay provenance checks and
  fresh 60-site PE/generator inventory verification described above passed.
- Existing Debug/WASM timer probe passed: blocking caller, chained callbacks,
  cancellation, shutdown and restart. Worker MessageBox/fatal diagnostic probe
  passed with its **expected guest exit 42**, preserving termination. These are
  technical tests, not a new gameplay or sound validation.
- Main URL HTTP checks confirmed Modern build **nfs3-modern-perf-20261025T142100Z**,
  matching HTML hash, all four artifact lengths/build headers, no-store, COOP
  same-origin and COEP require-corp. Disk artifact hashes also match build-info.
  JS/WASM/data were checked by disk/package verification, not independently
  hashed from every HTTP response. Server PID 33371 was verified as this
  checkout's serve-web.py; it was not restarted or replaced.
- Existing server validates the four artifact hashes at startup; launcher checks
  page/server/runtime IDs and versions JS/worker/WASM/data URLs. It does not hash
  every browser download, and server startup checks do not detect subsequent
  directory mutation. No mismatch or cache cause is established in this session.
- Performance and Debug remain separate (Release -O3 -g2/assertions 1 versus
  Debug -O1 -g3/assertions 2 and extra diagnostics). They were not retuned.
  No fresh Safari game session or automatic race was launched during this audit.

## Next three small tasks, in priority order

1. **DirectSound membership/lifecycle regression probe (S2, P1).** Exercise real
   AudioDevice/AudioBuffer Play/Stop while the callback is active, duplicate Play,
   stop/restart and release boundaries. Record worker/callback ownership and
   prove the unsafe interleaving with deterministic coordination, not timing
   guesses. Only then make the smallest synchronization/ownership correction in
   its own authorized task; preserve format, mixing, simulation and timing.
   User validation after a correction: menu→race→results/menu→second race and
   listen for continuity; completed races remain manual.
2. **Persist only generated configuration across reloads (F1, P1).**
   Scope the first change to config.dat and storage readiness/error handling;
   preserve missing/corrupt-file defaults and INI precedence. Do not persist
   temp.mus or silently overwrite the packaged baseline. Technical isolated
   storage roundtrip plus user's change-setting→reload→verify test; extend player
   saves/records only after identifying their actual writes and formats.
3. **Window/client geometry contract probe (W1, P2).** Compare requested size,
   SDL logical size, guest GetClientRect and canvas backing/display size at the
   two proven callers for supported 640x480/800x600 transitions. Include invalid
   handles and observed flags 0x14. Establish any functional mismatch before
   implementing resize or notifications. User checks framing, menu navigation,
   name edit and menu→race→menu; no rendering optimization or desktop-move fiction.

These are evidence-backed risks/features/tests, not three claimed failures of
the successful race. CRT math-path reachability, Modern initializer test coverage
and the conditional HUD references remain subsequent compatibility work. No
new correction, persistence mechanism, instruction implementation, commit or
push was made after the checkpoint.

## Later persistence validation and deferred incident

The user manually confirms name retention after OK/saving/reload and working
Options → Audio with settings retained after reload in Safari on
**nfs3-modern-storage-fixed-20261026T225248Z**. This does not validate a completed
race, audible quality or other configurations on that build. See
[manual validation](manual-validation.md) for the technical/manual boundary.

The same user reports **Options → Credits → More** freezing the game. This is
**low priority and explicitly deferred**. Its cause is unknown; it is not being
reproduced or investigated in this checkpoint or the subsequent CRT review.
