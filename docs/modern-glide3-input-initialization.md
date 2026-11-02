# Glide3 preview stack overflow: DirectInput initialization

**Image follow-up:** [startup image diagnosis](modern-glide3-startup-image.md)
shows that this corrected build already presents a recognizable introduction
at eight seconds. The black15-second observation below is historical evidence,
not a demonstrated persistent image failure. The next confirmed boundary is
menu texture binding after automatic movie completion.

## Demonstrated cause

Affected build: **nfs3-glide3-game-preview-20261030T105701Z**.
Corrected build: **nfs3-glide3-game-preview-20261030T111308Z**.
URL:
http://127.0.0.1:8001/glide3-game-preview/nfs3-glide3-game-preview-20261030T111308Z/nfs3hp.html

Guest global **0x554ee4 is the DirectInput interface pointer**, represented by
the existing runtime's IDirectInput2 object. It is not renderer initialization,
fog state or a THRASH return value. The native initializer passes its address
to DirectInputCreateA as the output parameter.

The existing COM allocator started with `s_memory=nullptr` and
`s_firstFreeBlock=0`. Only DirectDrawCreate initialized the pool. The functional
Glide2 controller imports DirectDrawCreate; the Modern Glide3 controller does
not import DirectDraw. The original controller calls its DirectDrawCreate
tail thunk6000dab8 from native60001e4c (IAT6000e248). DirectInputCreateA therefore reached ComAlloc before
any pool initialization, received address **0**, constructed an object there
and returned **HRESULT=0 with a NULL output**. Its vtable had not been initialized
either. This violates the successful creation contract and explains the
native retry, without blaming a graphics state or callback.

This sequence was reproduced before changing COM. It is not inferred solely
from the repeated stack frames or from a previously fixed translation issue.

## Native flow, state ownership and ABI

Read-only Modern executable SHA-256:
`240a083a78ac3b836f0bdf3fe643a1c6568c12eefa5a186a2f6edd808596dca6`.
Capstone decoded the original bytes. The corresponding generated C++ matches
the control flow; no function-boundary or local-jump translation defect was
found in this path.

| Address / function | Native meaning |
| --- | --- |
| 434f20, range through RET at 434fc1 | Initializes input metadata and DirectInput only when 554ee4 is NULL. Saves/restores EBX, ECX, EDX, ESI, EDI, EBP. |
| 434f8b..434fa5 | Builds arguments `(GetModuleHandleA(NULL), 0x500, &global, NULL)` and calls thunk 533ee0. GetModuleHandleA's one argument is independently popped. |
| IAT 53454c | KERNEL32.GetModuleHandleA, mapped runtime token400a39. |
| 533ee0 / IAT 5347b8 | Real tail JMP to DINPUT.DirectInputCreateA, runtime token400ace; no extra guest return slot. |
| 434faa..434fb6 | Nonzero HRESULT clears the pointer and returns. HRESULT zero calls 4350a0. |
| 4350a0, native RET at 435227 | Mouse acquisition/setup. If the interface is NULL, **CALL** 434f20 at4350b3, then recheck. The retry is not a local JMP misclassified as CALL. |
| 4350c8 onward | With a valid interface, accesses its vtable and CreateDevice at offset12 using the system-mouse GUID. Later setup is outside the isolated prefix test. |

The initializer's DirectInput wrapper is stdcall: four 32-bit arguments,
32-bit HRESULT in EAX, 20 bytes popped including the return slot. Nonvolatile
EBX/ESI/EDI/EBP are preserved. The whole isolated initializer also restores
its saved ECX/EDX and returns with the expected guest stack position. Failure
of publication occurs **before** the native success branch, not through a
misread return or delayed callback.

Writers of 554ee4 are the DirectInputCreateA output publication, native failure
clear at434fae, and cleanup clear at435084. Cleanup sub_434fd0 releases the
interface through vtable offset8 at43507f before clearing it. Other consumers
are sub_4350a0 (mouse), sub_435600 (keyboard/device setup), sub_435690
(additional device setup) and sub_4366e0 (device enumeration). These meanings
come from their GUIDs and interface calls, not from guessed symbol names.
All direct global references found in the generated translation were checked
against the native instructions. The initial image value is zero.

Neither ComAlloc nor the DirectInput interface constructor calls guest
callbacks. Actual guest API calls are serialized by the existing VM execution
lock. No evidence of callback-driven reentry was found: in the controlled
failure the API returns first, then the two native functions call each other
because success was returned without publishing an object.

## Controlled reproduction and bounded diagnostics

`scripts/generate-glide3-input-init-probe.py` emits a separate ignored fixture
from **71 decoded instructions** of the hash-verified executable:

- Full434f20 initializer and real533ee0 import tail thunk.
- The4350a0 acquisition prefix through4350c8.
- An explicitly labeled memory-clear helper double; an observer boundary
  before mouse creation returns through the native common epilogue layout.

`tests/web_glide3_input_init.cpp` calls actual GetModuleHandleA and
DirectInputCreateA via their typed stdcall wrappers. It executes no game main,
driver, rendering, menu, input injection, audio stream or race.

Before the fix, the `--expect-missing-pool` reproduction recorded:

```text
434f20: state=0
DirectInputCreateA(hinst=1, version=0x500, output=0x554ee4, outer=0)
returned HRESULT=0, output=0, popped=20
4350a0: state=0 -> 434f20
DirectInputCreateA returned HRESULT=0, output=0, popped=20
4350a0: state=0 -> 434f20
INPUT-INIT-BROKEN-REPRODUCED
```

Only this intentionally broken **test observer** stops after two NULL-success
cycles, before overflowing the host stack. It is not installed in the game,
not part of the correction, and does not make the failing case pass as normal
initialization. The archived baseline log is
`local/glide3-feasibility/input-broken-repro.log`. Running that negative
expectation with corrected COM is intentionally no longer a passing case.

The preview now traces at most four DirectInput calls: original arguments,
output before/after, HRESULT, object/vtable mapping, exact stack pop and
nonvolatile-register preservation. It delegates to the original API method.
No thousands of recursive traces, forced global value or recursive-call guard
were added.

## Minimal correction

`src/lib/winapi/com.cpp` now initializes the existing COM pool on the first
**ComAlloc**, regardless of the graphics driver. InitialiseComMemory becomes
idempotent, so a later DirectDrawCreate reuses the same pool/vtables and cannot
invalidate live DirectInput/DirectSound objects. The existing 1 MiB pool,
allocation/free-list behavior, vtables and API implementations are reused.

This is initialization ownership, not emulation of successful input creation:
the published pointer now refers to a real runtime object in mapped guest
memory with a registered vtable. No HRESULT, native call, state word or return
is overridden. There is no translator change because the native recursion is
correct when its successful-create contract is met.

The existing process-global, single-active-application COM ownership model
is unchanged. This is not a general COM allocator/concurrency/lifetime rewrite.
The idempotent initializer is not a guard suppressing the game's reentry; it
preserves already initialized infrastructure and live objects.

## Checks and actual Safari startup

Node/WASM passes the same native fixture in three separate processes:
DirectInput first, DirectDraw first and DirectSound first. Each checks valid
publication/vtable, absence of recursive reentry, preserved stack/registers,
repeated native initialization, explicit repeated pool initialization, late
DirectDraw and Release/free-list reuse. The prefix observer does not claim
full mouse acquisition or complete game initialization.

**66 Python tests pass**, including native-byte/branch checks and fixture
generation/overwrite refusal. Eight isolated Node/WASM controller cases pass.
Real SDL guest child-thread FS+4/TLS/VM-lock ordering, Modern APIs, memory
protection and config probes pass with the rebuilt shared core.

Safari GPU regression build **nfs-glide3-input-regression-20261030T111336Z**
retains four scenarios: lifecycle/contracts including LFB; normal native mode
initialization; normal pattern40 + ARGB1555-suite29 + fog15 readback checks;
and the historical separate29-sample fixture. These are synthetic probes,
not gameplay or Windows visual parity.

The actual corrected game preview was launched using **Start game only**.
It records:

```text
DirectInputCreateA: hinst=1 version=0x500 output=0x554ee4 before=0
COM pool initialized: base=0x354a000 firstObject=0x354a430
HRESULT=0 object=0x354a430 vtable=0x354a2d4 mapped=1 popped=20 preserved=1
```

The previous recursion/stack overflow does not recur during the **15-second**
observation after Start. The game continues initialization and front/back
LFB/clear/presentation activity. One screenshot was taken solely to establish
the automatically reached screen: **the canvas remains black**. No recognized
introduction/menu, textured game triangles/uploads, new explicit missing
Glide contract, assertions or fatal exceptions were observed. This is not a
successful visible game startup. No menu/options/race interaction occurred.

Initial checker attempts produced a **false launcher failure**: the game had
started, but the rolling log discarded `[preview-start]`. The checker now
preserves a bounded first2000-record prefix before its one launcher click,
plus the existing recent ring, and retains failed-launch snapshots. No
programmatic game input or rendering/state injection was introduced. Prefix
and recent windows can omit middle records; their counts are not session totals.
The screenshot is optional, taken once for this result. The early attempts
are not claimed as game failures or separate new defects.

Next minimum: isolate the continuing startup's black surface/intro path and
identify whether content is being written before its LFB publication. No new
format/state is implemented preemptively and no missing contract is invented
from the black screen. Existing evidence is enough to begin that investigation;
no additional user reproduction or full race is requested now.

## Reproduction and files

```sh
local/modern-tools-py313/bin/python -B scripts/generate-glide3-input-init-probe.py \
  --exe local/resource-audit-egqtxajs/patch-files/nfs3.exe \
  --output build/glide3-input-init-fixture-new
# With the existing sourced SDK/cache settings:
cmake -S . -B build/web-glide3-game-preview-v1 \
  -DNFS_GLIDE3_INPUT_FIXTURE="$PWD/build/glide3-input-init-fixture-new"
cmake --build build/web-glide3-game-preview-v1 --target web_glide3_input_init_test -j4
node scripts/run-web-probe.cjs build/web-glide3-game-preview-v1/web_glide3_input_init_test.js
node scripts/run-web-probe.cjs build/web-glide3-game-preview-v1/web_glide3_input_init_test.js --ddraw-first
node scripts/run-web-probe.cjs build/web-glide3-game-preview-v1/web_glide3_input_init_test.js --dsound-first
```

The fixture is generated, not handwritten C++ from the executable. Shared
correction: `src/lib/winapi/com.cpp`. Bounded live trace:
`experiments/modern-glide3/game_preview.cpp`. Technical fixture/target/tests:
new generator above, `tests/web_glide3_input_init.cpp`, `CMakeLists.txt`,
`tests/test_modern_glide3.py`. Log collection:
`scripts/check-glide3-game-preview.py`. Documentation updates link this report.
No generated game C++/JS/WASM was edited manually.

The driver and game generations v4, reference binaries and derived resources
are unchanged. New preview artifacts are staged separately, temporary MEMFS
only. The functional main clamp build and its real saves remain intact.
SDK memory-growth and large-bundle warnings remain visible; no stack size,
FPS, simulation, physical behavior, graphics contract or performance option
was changed. No installation, commit or push was performed.
