# Modern Glide3: environment lifecycle and first query gate

This report records the preceding gate. The later
[identity/capability provider gate](modern-glide3-backend-profile.md) now passes
the hardware-string query and stops at grTexMaxAddress(TMU0), with the default
catalog still empty and controlled capability values confined to tests.

## Result

The real translated THRASH DLL now passes grGlideInit and registers its error
callback. It queries GR_NUM_BOARDS twice, receives **zero exposed devices** in
Node, and stops explicitly at **grGetString(GR_HARDWARE)**. No context, texture,
resolution or drawing implementation was added. No game/browser was executed.

The DLL is still the pinned Modern THRASH Glide3x 1.3.0, SHA-256
`f15f4f574ddd94b057c7b6e43c17c290d12baf9f362d34004c488487033c689b`.
The preceding loader artifact remains in build/modern-glide3-loader-wasm-v1.
The new experiment is build/modern-glide3-lifecycle-wasm-v1; neither is served
as the functional game. All 21 pending CRT PCs remain fatal and none was reached
in this initialization path. This does not establish general CRT compatibility.

## Implemented subset

| Entry | Supported behavior | Remaining boundary |
| --- | --- | --- |
| grGlideInit, void / 0 arguments | Creates initialized environment state; repeated calls are idempotent, retain the callback and do not pretend to discover a GPU | No context or usable board is created |
| grErrorSetCallback, void / 1 pointer | Registers the pinned driver's Watcom EAX/EDX callback, or NULL; unknown ABI/address is rejected without replacing the previous registration | Arbitrary guest callback ABIs are not supported |
| grGlideShutdown, void / 0 arguments | Ends the environment generation, clears selection; repeated shutdown is harmless; a subsequent Init starts a new generation | No graphics resources exist to release yet |
| grGet, U32 / selector, byte length, guest output pointer | GR_NUM_BOARDS (0x0f) writes exactly four bytes and returns **4**, including with a zero device count; legal before Init | Other known Glide query selectors stop at an explicit missing-contract boundary |
| grSstSelect, void / signed device index | Requires initialized state and an exposed index; negative/out-of-range/unavailable indices report an error and leave selection unchanged | Node has no exposed devices, so no successful selection is claimed |

All three lifecycle entries have real void signatures. Their wrappers consume
the correct stack arguments without synthesizing EAX return values. The state
tests seed EAX and nonvolatile registers and check stack cleanup/preservation.

Callback registration is independent of context lifetime: it survives repeated
Init and Shutdown until replaced, explicitly cleared with NULL, or retired with
its owning application. This follows the separation between callback registration
and context cleanup in the released implementation. No callback is invoked after
the owning application has gone away. A future DLL-unload integration must retire
its callbacks before removing that module; this harness is not a general loader.

## Source and callsite evidence

The released [Glide3 interface](https://github.com/sezero/glide/blob/master/glide3x/h3/glide3/src/glide.h)
defines signatures, enums and the 16-byte GrResolution descriptor. Its
[query implementation](https://github.com/sezero/glide/blob/master/glide3x/h3/glide3/src/diget.c)
returns the requested byte count for successful GR_NUM_BOARDS output, including
zero boards; wrong lengths/null output do not write a result. The source history
also explicitly permits that query before grGlideInit. The
[initialization implementation](https://github.com/sezero/glide/blob/master/glide3x/h3/glide3/src/diglide.c)
can return from the void Init with no boards. Callback registration and shutdown
were checked in [gerror.c](https://github.com/sezero/glide/blob/master/glide3x/h3/glide3/src/gerror.c)
and [gglide.c](https://github.com/sezero/glide/blob/master/glide3x/h3/glide3/src/gglide.c).
These are interface/behavior references, not copied implementation code.

Read-only reference copies remain ignored under local/glide3-lifecycle-reference.
Git blob IDs examined: diget.c `844f763c9b34bc7a756368c385bc04a24819b471`,
diglide.c `9f83be757dc7dc05b212557352c9f74f0556ea4a`,
gerror.c `22810d5430c2d57535d207ae8899894d139fa934`,
gglide.c `89f0aecdd65294a817734adbcda95762b300c9e2`,
glide.h `e0d0a3c93485d3ede6e340b08ef8236992ea7f1b`.

The pinned DLL independently establishes these native callsites, now guarded by
a Python regression test:

- 600010e7 invokes Init with no arguments; 600010ed pushes callback60001880 and
  600010f2 registers it. Shutdown is called through its slot at60001111.
- 60001e68/1e6a request NUM_BOARDS with four output bytes. 1e70 retains the
  **API return value** in EDX; 1e7a compares requested index with the output count.
  Only the less-than branch reaches grSstSelect at1e88. Otherwise 1e7f returns
  the saved API return value.
- Consequently, with count0 and successful query return4, this native
  selectdisplay function returns4 while skipping device selection. THRASH_init
  then performs the second NUM_BOARDS query at1f4f, obtains count0, and still calls
  discovery18d8 before testing the count at1f69. This is verified native flow,
  not a port workaround or a fabricated board count.
- Discovery pushes GR_HARDWARE (0xa1) at18e8 and invokes grGetString at18ed.
  No resolution enumeration or context opening is reached in this run.

## Capabilities: three distinct categories

| Category | What this gate can truthfully state |
| --- | --- |
| Emulated interface guarantees | Guest ABI widths, pinned callback ABI, lifecycle ownership, query length/return semantics, and the current catalog of **zero exposed usable boards** |
| Backend implementation limits | No Glide3 context/storage/draw implementation, no device selection available, no formats or resolutions advertised; missing contracts stay fatal |
| Properties requiring a real backend/context | Texture limits, framebuffer/depth properties, memory interpretation, extension strings and usable modes have not been measured for this backend |

Zero means **the Node harness exposes no usable device**. It is not a measurement
of the machine's GPUs and not evidence that Safari lacks WebGL2 or any feature.
Initialization of host interface state is separate from successful graphics
initialization. Existing Glide2 capabilities are not silently reused as Glide3
claims. Fog, mip, texture or resolution support is not advertised by inference.

grGet supports only the consumer's reached NUM_BOARDS contract. It validates an
exact four-byte length and live mapped output range before writing. Wrong sizes,
null/unmapped/cross-boundary/overflowing buffers return0 with an error, preserving
buffer sentinels. Invalid enum values return0 without inventing a capability.
Known-but-unimplemented selectors, including MAX_TEXTURE_SIZE, abort explicitly
instead of allowing an invented limit or silent fallback. A separate negative
probe tests this distinction. No minimum/maximum texture size is supplied.

grQueryResolutions remains an explicit missing contract: its descriptor and byte
units are inventoried, but its implementation was not needed/reached. There is
no synthetic mode list, copied hardware identity or advertised 1280x720 capability
in this experimental route. The functional Glide2 route retains its modes.

## Callback ownership, errors and cleanup

Before dispatch, the adapter checks both the pinned guest entry01001880 and its
registered translated method pointer. It then invokes the driver's **register**
ABI with EAX=temporary guest message and EDX=fatal flag, a checked guest return
frame, and nonvolatile/stack preservation checks on normal return. Host calling
conventions are not cast to guest callbacks. The caller CPU snapshot is restored,
termination requests are retained, and temporary message storage lasts through
the callback even if it shuts down the environment.

The lifecycle tests register through the actual exported provider entry, invoke
the actual translated1880 callback and route its two-stack-argument report to a
clearly labeled recorder double. They verify severities2/0 for nonfatal/fatal
flags, invalid registration retaining the old callback, NULL disabling it,
CPU/stack preservation and shutdown during a callback without invalidating its
message. The fatal-flag test is an ABI fixture; it does not claim an actual fatal
driver error was recovered. Missing-contract adapters still abort unconditionally.

The real THRASH run registers its own callback but has no API validation error
before reaching the missing string contract. Thus callback invocation/error
recovery is technically tested with doubles, not claimed as a real THRASH error
path. Shader, texture and LFB layouts remain unexercised here.

## Real observed initialization

```text
DllMain PROCESS_ATTACH -> returns1, saved handle0x20001
56 procedure names resolved; absent entries still point to fatal boundaries
grGlideInit: generation1, initialized environment, boards0, no-context/not-probed
grErrorSetCallback: 0x01001880, pinned Watcom EAX/EDX ABI
grGet(NUM_BOARDS,4,out): writes0, returns4
grGet(NUM_BOARDS,4,out): writes0, returns4
grGetString(GR_HARDWARE=0xa1): explicit fatal missing contract
```

The symbolized stack names missingGlide/failGlide<45>,
modern_glide3_thrash::sub_10018d8 and sub_1001eb0. There is no successful device
selection or THRASH_init completion. grGlideShutdown is exercised in technical
state tests; the real run aborts at the missing contract before shutdown.

## TLS and FS+4 scope

Each mode logs the existing runtime thread ID, the API's FS+4-derived ID, its FS
base and the number of registered TLS contexts. The real run uses **one** context,
runtimeId=apiId=1, and does not call CreateThread. Normal test modes retire that
context and verify zero registered contexts at exit. Fatal runs terminate the
process; they do not claim to execute normal retirement or DLL detach.

The TLS test deliberately interleaves a second synthetic context key, checks
isolation/free/reuse, and retires it before ending the primary context. It does
not create a second host thread. The 64-slot TLS adapter and prior FS+4 fix are
unchanged semantically. This is not validation of general guest-thread creation,
thread attach/detach callbacks, host-thread stress or future game integration.
Those need explicit TLS start/retirement hooks for every guest execution thread.

## Technical checks and reproduction

Generation is separate at build/modern-glide3-lifecycle-generation-v2, with
14 emitted files, 21 unsupported CRT PCs and the existing collision audit. The
standalone harness compiles and links with the prior, unchanged shared core.
No new runtime dependency, shared opcode implementation or renderer code is added.

Use the same command as the loader report with a **new** generation output, then:

```sh
source "/Volumes/WD Black SN770 2TB/Development/emsdk/emsdk_env.sh"
export EM_CACHE="$PWD/local/emscripten-cache"
export EM_PORTS="$PWD/local/emscripten-ports"
emcmake cmake -S experiments/modern-glide3 -B build/modern-glide3-lifecycle-wasm-v1 -G Ninja \
  -DGLIDE3_PYTHON="$PWD/local/modern-tools-py313/bin/python" \
  -DGLIDE3_GENERATED_DIR="$PWD/build/modern-glide3-lifecycle-generation-v2" \
  -DNFS_EXISTING_CORE="$PWD/build/web-glide3-loader-core/libnfs_core.a" \
  -DGLIDE3_BUILD_LOADER_HARNESS=ON \
  -DGLIDE3_REFERENCE_DIRECTORY="$PWD/local/resource-audit-egqtxajs/patch-files"
cmake --build build/modern-glide3-lifecycle-wasm-v1 --target modern_glide3_loader -j 4
node scripts/check-modern-glide3-harness.cjs
```

The checker runs modules, ABI, TLS and lifecycle-state modes to successful exits,
then checks two expected failures separately: a known unsupported capability
query and the actual THRASH initialization boundary. It rejects unexpected
unsupported instructions, memory/stack errors, wrong board counts or accidental
device selection in the real trace. Logs are bounded initialization traces under
local/glide3-feasibility/lifecycle. No per-frame logging or manual phase markers
are introduced.

The **56 Python tests** include the new pinned lifecycle/query callsite check.
The lifecycle WASM tests cover repeated Init/Shutdown/reinit, callback ownership
and clearing, exact outputs/byte counts, guarded buffers, invalid enums and device
rejection. Valid device selection and GPU properties remain unvalidated because
there is no device backend. The shared runtime sources have not changed in this
gate; existing API, memory and configuration probes are regression checks only.

## Changes and next increment

Changed: experiments/modern-glide3/loader_harness.cpp, tls_runtime.h, contracts.json;
new glide3_environment.h; scripts/glide3_harness.py, modern_glide3.py,
check-modern-glide3-harness.cjs; tests/test_modern_glide3.py; this report and the
historical loader/feasibility report links. No shared runtime, renderer, translator
opcode, launcher, original input or served artifact is changed.

Next define a truthful source of backend identity/capabilities for
**grGetString(GR_HARDWARE)**, then the specific subsequent grGet selectors. A
separate real-context capability probe may be needed, without claiming that its
limits implement the missing Glide3 texture/draw contracts. Do not invent a
Voodoo/nGlide identity or expose a synthetic board to pass this gate. Context
opening and rendering remain separate future increments.

The functional build remains nfs3-modern-texture-clamp-20261029T025113Z on
http://127.0.0.1:8001/nfs3hp.html. The user has since tested this clamp build and
reported no anomalies; this is not exhaustive validation of every material.
No preview replacement, browser/game execution, commit, push, installation,
nGlide translation or D3D9 implementation occurs in this gate.
