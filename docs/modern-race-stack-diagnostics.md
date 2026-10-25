# Modern race-loop stack overflow

Historical investigation record. Modern is now the only active target, served
at the main URL. Use [the active Modern guide](modern-active-development.md)
for current commands and limitations; original-serving and preview instructions
below describe the earlier stages.

**Manual milestone:** the user subsequently completed a full Modern race without
problems in Safari 26.2 with `nfs3-modern-stack-fixed-20261025T132916Z`.
See [manual validation](manual-validation.md) for the exact evidence boundary.
The earlier partial observations below remain separate from this manual result.

Checkpoint `65c8bc2f86c0132a1b334e936de95cc4217717ce` and all later work are
preserved. This investigation made no commits or pushes. Original resources,
the Modern input PE and its derived resource layer were not changed.

## Cause verified against the executable and Safari

The original executable has one routine at `0x4c4e40`, ending in RET at
`0x4c5510`. Addresses `0x4c4e84` and `0x4c5281` are internal control-flow labels,
not newly introduced Modern functions. Modern modifies the existing routine:
for example, it replaces a call at `0x4c4e70` with five NOPs, inserts a JMP at
`0x4c4f13`, and leaves NOP padding at `0x4c524e..0x4c5280`. It advances the same
simulation counter at `0x4c5243` instead of the original `0x4c5276`.

The disassembler's padding heuristic separated this one loop into fragments
starting at `4c4e40`, `4c4e6c`, `4c4f16`, `4c524e` and `4c54f0`. Additional entry
wrappers named `sub_4c4e84`, `sub_4c5281`, `sub_4c4f21` and `sub_4c4ef4` made
cross-fragment guest JMP/Jcc instructions become C++ `return sub_...` calls.
Inspection of the pre-fix production WASM confirms ordinary `call`, not
`return_call`. These mutually recursive host calls never return during racing.
The guest JMP does not push a guest return address, so emulated ESP stays fixed
while the host call stack grows. This is a routine-boundary translation error;
the examined jump destinations themselves are correct.

The backward branch bytes at `0x4c54ae..0x4c54eb` are identical in the original
and Modern PE. Original's generated routine uses local gotos for this cycle.
No Android implementation was copied. The existing pinned Modern PE SHA-256
check guards the new, independently verified merge hints.

## Before-fix observations

Safari 26.2, M2 Pro, Corvette B / Hometown / Single Race, build
`nfs3-modern-stack-before-20261025T125031Z`. Both diagnostic builds use Release
`-O3 -g2` compilation and linking, assertions 1, symbols and the same diagnostic
instrumentation. WASM and pthread stack settings remain 4 MiB. The earlier
production WASM also contains the recursive calls, independently of the added
RAII diagnostic scopes.

| Run | Presentation cap | Active translated-loop calls at failure | Simulation updates | Counter | Last visible race HUD |
| --- | ---: | ---: | ---: | ---: | --- |
| before-60-a | 60 | 1,849 | 388 | 390 | 0:04.18, 0 KPH |
| before-60-c | 60 | 1,849 | 384 | 385 | Approximately four seconds |
| before-15-a | 15 | 1,891 | 641 | 642 | 0:12.00; car moving |

The low-FPS run was intended to be stationary, but its final screenshot shows
movement. It is evidence of the call cycle at a different presentation cap,
not a perfectly matched stationary performance comparison. No race was completed.
Submitted-frame windows are around 44–45 FPS at cap 60 and 15 FPS at cap 15;
partial loading/failure windows must not be compared as steady-state rendering.

Growth begins immediately: the first run records depths 51, 125, 203, 281,
363, etc., with zero exits, up to 1,849. At the instrumented loop checkpoints,
ESP remains `0xbbed44` and EBP `0xbbed4c`. The two 60-cap failures are about
12 seconds after first loop samples, including the game's start countdown;
the 15-cap failure is about 20 seconds after first samples. Simulation advances
at approximately 32 ticks/s under both caps. The failing count is neither a
fixed HUD time nor a fixed number of simulation updates. Render/body/idle paths
contribute different numbers of host calls per update. Exhaustion can occur in
an ordinary nested rendering call at slightly different accumulated depths.

The recorded state word (`0x6fd3a0`) and loop exit flag (`0x7d369c`) stay zero
at these checkpoints. The last-edge rings repeatedly contain the same loop
heads/backedges, not a newly appearing timed event. Timer callbacks keep feeding
the source counter. This does not claim that every game state variable is traced;
progressive depth from entry, verified control flow and the constant-depth fix
are the evidence for the cause.

Safari's exception provides 100 native/WASM frames, already named by the symbol
map. The audit also saves the **complete instrumented race-fragment chain**
(1,849 or 1,891 entries, no truncation), raw browser logs, symbolized logs,
last-edge rings and screenshots. This is not a claim that Safari supplied an
unlimited native stack trace for all uninstrumented outer callers.

## Minimal correction and regression fixture

`scripts/modern-layout.json` supplies four explicit merge hints to the existing
reducer. `disassemble_nfs3hp_modern.py` adds them only for the fingerprinted Modern
input. Original's merge list is unchanged. The five fragments now form one
routine, so the generator emits local gotos for the race cycle. No generated
C++, JS or WASM was edited by hand.

The local audit checks 476 emitted instruction comments against PE bytes, all
86 branch destinations against decoded instruction boundaries, and both real
CALL consumers: they enter `0x4c4e40`, not its interiors. The original RET and the
existing unlock / sleep(0) / lock yield remain present. No targets, physics,
AI, audio, timers, MMX/FPU behavior or stack sizes were removed or altered.

`tests/test_routine_merges.py` creates a small, asset-free padding-split JMP/LOOP
fixture. Without the hint it would emit an external recursive call. After the
real reducer and branch generator run, an `-O0` executable executes 100,000
iterations using local branches and unchanged guest ESP. The other seven
translator tests also pass.

## Diagnostic configuration and reproduction

`NFS_WEB_STACK_TRACE` defaults OFF. When explicitly ON, it instruments only
the translated routine spanning `0x4c4e40..0x4c5510`, retaining the actual guest
instruction PCs. Atomic counters, a fixed-capacity active chain and 32 last-edge
records capture depth, entries/exits, update count, thread, ESP/EBP, state and
the source/simulation/timer counters. Timer counts are ticks, not milliseconds.
The page samples the aggregate twice per second and captures the full chain once
on a browser error; there are no per-instruction console messages.

Only this opt-in configuration accepts `?diagnosticFps=15`, `30` or `60` to
add presentation waiting. It does not change guest time or the timer scheduler.
Normal builds retain the existing presentation delay. A cap is an upper bound,
not a promise of achieved FPS. Manual phase labels in performance logs are
annotations; use nonzero loop samples and visible HUD screenshots to establish
that a race really started. A menu or loading screen labelled `race` by an early
manual marker is not race evidence.

Reproduce generation into a **new ignored output directory**:

```sh
PYTHONDONTWRITEBYTECODE=1 local/modern-tools-py313/bin/python \
  disassemble_nfs3hp_modern.py \
  --patch-directory local/resource-audit-egqtxajs/patch-files \
  --output build/modern-stack-after/disassembly_modern
```

The existing output above is retained; choose a fresh directory for regeneration.
Exit 2 still reports the known incomplete translation, not successful support for
those instruction sites. Configure a separate Emscripten build with
`NFS3_VARIANT=modern`, its new `NFS3_MODERN_DISASSEMBLY_DIR`,
`NFS3_WEB_DATA_DIR=local/web-data-modern`, `CMAKE_BUILD_TYPE=Release` and
`NFS_WEB_STACK_TRACE=ON`. Publish metadata only with the explicit
`--allow-incomplete-modern-preview` flag.

## Verification and remaining boundary

Generation and linking succeed for the implemented paths. The generator still
reports **60 explicit unsupported CRT sites**: LES 18, FNSAVE 5, FRSTOR 5, INT6 32.
They remain fatal and are never translated as NOP. PlaySoundA still returns FALSE
for sound requests; this does not describe the game's other audio paths.

Fixed build `nfs3-modern-stack-fixed-20261025T131012Z` reaches an actual race in
Safari 26.2. The stationary 60-cap observation reaches **1:44.31** on the HUD,
0 KPH, with 3,589 updates, one entry, zero exits and maximum depth **1**.
No RangeError or other fatal browser exception occurs during that observation.
This is a partial stationary race test, not a driven full race or results check.

The same corrected build at the 15-cap setting reaches **1:36.59**, 0 KPH,
with 3,340 updates, one entry and maximum depth **1**. Across the full observed
counter intervals, simulation rates are 32.005 ticks/s (60 cap) and 31.995
ticks/s (15 cap); the failing builds measured 31.936–32.027 ticks/s. Thus lower
presentation frequency has not been used to alter the simulation clock. After-fix
submitted FPS are around 38 (60-cap run, median of sampled race windows) and
15.2 (15-cap run, millisecond pacing). These longer runs are not matched rendering
benchmarks against the earlier 12-second failures. Audio-source short-event and
mprotect-failure counters are zero in the recorded race windows; this does not
replace human listening or a driven race test.

Original regression build `nfs3-original-check-20261025T131235Z` compiles and links.
Its Node runtime/resource check (965 assets), launcher/coherence tests and WinAPI
probe pass. Modern's runtime/resource check (972 assets) and launcher/coherence
tests pass too. Node probes do not validate graphics, input or gameplay.

That rebuilt original also reaches an actual stationary race in Safari 26.2,
observed through **1:48.40**, 0 MPH, without a fatal browser exception. This
checks the shared runtime with stack tracing OFF; it does not repeat or extend
the user's earlier full-race acceptance. The preserved original server artifacts
were hash-checked and restored after temporarily serving this regression build.

Delivery build **`nfs3-modern-stack-fixed-20261025T132916Z`** uses the same
corrected translation and diagnostics. Its final rebuild clarifies the page's
warning as **no complete-race validation**, and metadata records whether stack
tracing is enabled. The earlier `131012Z` runs above remain separate evidence.
The delivery build was then tested independently in Safari through **1:49.54**,
0 KPH, with 3,757 updates, one entry and maximum depth **1**, without a fatal
browser exception. Its HTML/JS/WASM/data hashes match published metadata, and
the served build-ID header matches the visible page and runtime IDs.

The preserved original URL is http://127.0.0.1:8001/nfs3hp.html and Modern is
http://127.0.0.1:8001/modern-preview/nfs3hp.html. Resources remain separate.
Use the page's visible build ID and **Download log** when reporting a test.
The user subsequently reported completing a Modern race with the delivery build;
no automatic race completion was performed. Saves remain temporary MEMFS, and existing unsupported positioning
and CRT limitations still apply.

Historical reproduction procedure: open the Modern URL, verify delivery build ID `132916Z`, select
Corvette B / Hometown / Single Race, and drive beyond 60 seconds before attempting
to finish the race and reach results. Check controls and listen for audio faults.
Download the log if anything fails and record the HUD time and whether the car
was moving. For the presentation comparison only, reload the same URL with
`?diagnosticFps=15`; the lower image rate is intentional. Returning to the
original URL selects its preserved build and original resource layer.

Local evidence is under ignored `local/modern-stack-woy40u5q/`. It contains game
screenshots and diagnostic/generated material and must not be committed.
