# Modern Glide3 THRASH: isolated translation feasibility

The report below records the translation-only gate. The subsequent
[isolated loader/ABI gate](modern-glide3-loader-harness.md) executes the DLL's
PROCESS_ATTACH and reaches an explicit missing grGlideInit contract in Node/WASM.
The later [lifecycle/query gate](modern-glide3-lifecycle.md) advances to the
missing grGetString(GR_HARDWARE) contract without fabricating devices.
It does not execute the game or supply a Glide3 renderer. The earlier generation
paths below are historical; regenerate into a new folder with the current profile.

## Result and scope — 2026-10-29

Architecture B is the accepted direction. The exact supplied Modern Glide3
THRASH DLL can be emitted by the existing translator, compiled into WebAssembly
objects and linked with the existing core. **This proves structural feasibility,
not DLL initialization, a working Glide3 implementation or Windows visual parity.**
No entry or THRASH routine from the experimental DLL was executed. No game main,
game, browser or GPU was executed.
There are no new host Glide stubs, fallback successes or renderer changes.
The 21 remaining unsupported CRT PCs retain fatal address/instruction diagnostics.
The earlier 60 pending instructions in the operational route remain deferred.

The active route remains Modern executable + translated original Glide2 driver.
Its functional artifact is still **nfs3-modern-texture-clamp-20261029T025113Z** at
<http://127.0.0.1:8001/nfs3hp.html>. The user has since tested this clamp build
and reported no anomalies; this does not establish exhaustive material coverage.
The experiment is not staged, served, selected by the launcher or linked into
that build. No commit or push was made; all preceding pending changes survive.

## Exact input and read-only handling

Input relative to the checkout:
`local/resource-audit-egqtxajs/patch-files/drivers/nglide/voodoo2a.dll`.
The patch's glide3x/dgvoodoo copies have the same pinned hash. They are distinct
from the original Glide2 voodoo2a used by the active translation.

| Property | Verified value |
| --- | --- |
| SHA-256 | `f15f4f574ddd94b057c7b6e43c17c290d12baf9f362d34004c488487033c689b` |
| File bytes | 69,120 |
| Product / file version | Modern Glide3 THRASH **1.3.0** / **2016.10.03.0017** |
| Description | Glide3x THRASH API v104; version resource identifies VEG and its Future Cop basis |
| PE / machine | PE32 / `0x014c`, 32-bit x86 |
| Preferred base / image extent | `0x60000000` / `0x17000` |
| Entry | RVA `0x4342`: JMP to Watcom dispatcher `0x4ab0` |
| Relocations | 1,607 HIGHLOW + 7 ABSOLUTE padding entries |
| TLS directory | Absent; this does not exclude CRT-managed TLS/imported TLS APIs |
| Exports | 34 decorated THRASH exports, including init, setvideomode, drawing, texture and LFB exports |
| Static imports | 4 USER32 + 56 KERNEL32; no statically imported Glide or D3D9 |
| Dynamic Glide loader | 56 mandatory decorated names; separate optional extension lookup |

| Section | RVA | File offset | Raw extent | Flags |
| --- | --- | --- | --- | --- |
| .code | 1000 | 0400 | ca00 | 60000020 |
| .idata | e000 | ce00 | 0800 | c0000040 |
| .data | f000 | d600 | 1e00 | c0000040 |
| .bss | 11000 | 0 | 3000 | c0000080 |
| .edata | 14000 | f400 | 0600 | 40000040 |
| .reloc | 15000 | fa00 | 0e00 | 42000040 |
| .rsrc | 16000 | 10800 | 0600 | 40000040 |

All section VirtualSize fields are zero in this Watcom PE. The existing loader
uses raw extents, represents BSS as zero-filled storage (not file offset zero),
rebases HIGHLOW entries and discards the relocation section after processing.
Do not use a generic memory-image dump that copies headers into this BSS.
Actual experimental guest image mapping has not been exercised.

Only read-only PE inspection and generated local outputs are used. Input hashes
are checked before and after generation. No external implementation is copied;
the public Glide interface is consulted for ABI facts. The PE, DLLs, byte arrays,
generated translation and compiler outputs remain under ignored local/build
directories and must not be published. No nGlide translation or D3D9 work occurs.

## Separate generation profile and resolved boundaries

`scripts/modern-glide3-profile.json` pins the input and uses guest base
`0x01000000`, namespace/library **modern_glide3_thrash(.dll)** and owner
**modern_glide3_probe**. These names intentionally cannot replace voodoo2a.dll or
glide3x.dll. The base is for this isolated experiment, not an approved combined
application memory layout. Output must be a NEW directory under local/ or build/;
existing destinations are rejected.

The first linear sweep decoded name/pointer tables as instructions and failed
on a spurious LOCK ADD. Further decoded HLT/privileged instructions also belonged
to data. These were classification errors, not a need to implement those opcodes.
All their bytes remain present in the relocated section image.

| Reviewed RVA range / entry | Binary evidence and treatment |
| --- | --- |
| 1004–1010 | Padding after INT3/JMP trap at 1000/1001; real module callback starts at 1010. Trap is preserved. |
| 111e–12e8 | Two alignment bytes, 56 name/slot pairs at 1120–12e0 and zero terminator. Loader at 1097–10b8 reads names and slots with LODSD/GetProcAddress. Preserved as data. |
| 18b0–18d8 | Wrapper-name/capability records and terminator. Consumer at 18f5–1923 compares names, advances eight bytes and extracts capability bytes. Preserved as data. |
| 4347–43b6 | Copyright record after the entry JMP. Exact first subsequent instruction is PUSH EBP at **43b6**; ending the data range early turns string bytes into segment/REP prefixes. |
| 48ca / 48ff | JECXZ/JNE enter MOV EDI,ECX inside the immediate bytes of TEST AX,cf89 at 48c8/48fd. Fallthrough must execute TEST and skip MOV; the branch executes MOV. Existing split-instruction support represents both paths. |

No shared opcode generator or runtime primitive required modification. The fixes
are pinned DLL-specific data boundaries, alternate entry hints and callback
discovery in the new generator, not manual edits to generated C++.
The synthetic overlapping-instruction test executes both paths and checks EDI,
ECX, EAX and flags with the real CPU type. Wrong fingerprints, overlapping profile
ranges, overwriting output and modified/extra generated files are checked too.

## Callbacks, initializers and indirect control flow

The final report contains 514 registered function entries, 216 relocations whose
values point into the code section and 499 indirect call/jump sites. These counts
are not reachability or callback counts. Some code-section addresses point to
data or local jump labels; adjacent code-pointer candidates do not prove the
length or semantics of a function table.

The reviewed callback entries include:

- `1010`: module callback stores the module handle; RET 12.
- `1840`: default report callback, two stack arguments; RET 8.
- `1880`: passed to grErrorSetCallback at `10ee/10f2`. Its body consumes
  message/fatal in **EAX/EDX**, then invokes the reporting callback. A future
  host adapter must match this concrete register ABI, not blindly invoke it as
  a host C callback or assume the public C callback's calling convention.
- `2390`: six-stack-argument window/message callback, RET 24. Registered through
  the host callback at `244b–2455`, then triggered by PostMessageA(message 0x465)
  at `2485`; the driver waits on its event at `2494`. Thread/message pumping and
  event completion must be tested together before runtime integration.

The entry dispatcher at `4ac9` uses the four-reason table `4aa0` with targets
`4ad1/4af3/4bdc/4bf9`. State/sync tables at `28d4`, `2a74`, `2a98` and the CRT
FDIV table at `10b8c` retain their original destinations. Existing mixed local /
external jump handling and instruction-boundary validation are reused unchanged.

Watcom initializer records are eight six-byte state/priority/function records at
`10b40–10b70`, walked by `5b0c`, through indirect dispatcher `5b00`. Targets:
`5550, 6070, 4a90, 60dc, 8918, 67e0, 9840, a140`.
Seven finalizers at `10b16–10b40`, walked by `5b5c`, target
`55f0, 4a48, 4a91, 5ac0, 89fc, 666c, 81ac`.
These are included as known callback entries, including the otherwise unsplit
`5ac0`. No initializer or finalizer was executed.

## Remaining valid instructions — no expanded CRT implementation

| Family | Native addresses (base 60000000 + listed RVA) | Evidence / limitation |
| --- | --- | --- |
| INT 6 (16) | 4e72, 4e7d, 4eb6, 4ed1, 4f46, 4f65, 4fea, 5009, 508e, 50ad, 5132, 5151, 51d6, 51f5, 527a, 5299 | Valid CD 06 software-interrupt instructions in function 4e5f's 64-way FDIV dispatcher. They are fatal slots, not a request to synthesize a CPU exception of that number. |
| FNSAVE (1) | 6091 in function 6090 | Valid x87 save helper; no complete x87 state-image contract implemented. |
| FRSTOR (1) | 6098 | Valid paired restore helper; same dependency. |
| LES (3) | 6c16, 6c6e, 6cf7 in function 6b70 | Valid segmented loads in CRT formatting/argument paths; consumer at 54fe. Segment/base semantics are not supplied merely by compiling. |

The direct FDIV caller at `448b/4490` selects **15**, which is not an INT slot;
the existing dispatcher inspector verifies this against this DLL, independently
of the Modern executable. It does not exclude other selectors/indirect callers.
FPU detection/setup at `609c` references save/restore helpers; initializer `60dc`
can enter that path conditionally. This is a concrete dependency to resolve in an
isolated initialization gate, not proof that normal startup executes FNSAVE or
that those instructions are unreachable. No segment, interrupt or x87 semantics
were added. Reaching any remaining unsupported PC still reports and traps.

## Required Glide3 ABI and implementation status

The full 56-entry typed inventory is
[`experiments/modern-glide3/contracts.json`](../experiments/modern-glide3/contracts.json).
Generation matches its names and 4-byte stack slots against the actual PE loader
table; generation-info additionally records slot RVAs and direct call sites.
Calls through registers/aliases do not appear as direct slot calls, so an empty
call-site list is not evidence of non-use.

Interface facts come from the released
[Glide3 header](https://raw.githubusercontent.com/sezero/glide/master/glide3x/h3/glide3/src/glide.h)
and the pinned DLL's parameter setup/consumption. All addresses and pointers in
the guest contract are 32-bit. Host pointers must not be substituted for guest
pointers. Normal decorated Glide entries use stdcall; callbacks require their
separate, checked ABI. No optional extension is advertised by this experiment.

| Contract group | Required functions / facts | Status and priority |
| --- | --- | --- |
| Library and reporting | grGlideInit/Shutdown, grErrorSetCallback | Missing experimental host contract. Required at loader stage. All 56 names are mandatory to its lookup loop even before drawing. |
| Capabilities and resolution | grGet, grGetString, grQueryResolutions, grGetProcAddress, grSstSelect | Missing. Must expose real supported capabilities, valid guest buffers/strings and checked output sizes. Do not report 2048/mips/extension support before implementing it. |
| Context | grSstWinOpen returns context token; grSstWinClose takes it; grRenderBuffer | Missing. Must negotiate actual modes/buffers and maintain context lifecycle. Optional grSstWinOpenExt/PIXEXT detection needs separate handling; absence must remain real absence. |
| Vertex input and primitives | grCoordinateSpace, grVertexLayout, grDrawPoint/Line/Triangle, grAADrawTriangle | Missing Glide3 adapter. Required before a first frame. Never cast to the old 60-byte Glide2 vertex. |
| Clear/present/synchronization | grBufferClear/Swap, grFinish | Missing Glide3 contract; reuse host window/presentation only after checking threading and ordering. |
| Raster and color | grClipWindow, grCullMode, color/alpha combiners, blend/test/reference, depth mode/function/mask/bias, chromakey mode/value, dithering, enable/disable | Individual signatures inventoried; no experimental implementation. Preserve all relevant draw states, including unsupported requests as explicit failures. Old same-named wrappers are not automatic ABI/semantic compatibility. |
| Fog | grFogMode/ColorValue/Table | No new implementation. Reuse numerical work only after checking Q/layout/scales and batch state; parity comparison must use Fog Original. |
| Textures and samplers | min/max address, calc memory, source, full/partial upload, table upload, filter, clamp, mip mode, LOD bias, texture combiner | Missing Glide3 ownership/storage/state contract. Required before textured first frame. Do not infer effective full mip chains from these names or the presence of an upload loop. |
| LFB and gamma | lock/unlock/read/write; guGammaCorrectionRGB | Required loader names and exported THRASH consumers identified; actual guest LFB packing/ownership and gamma policy still need focused verification. Do not claim menu compatibility without the paths it actually uses. |

Concrete structure/vertex observations:

- GrTexInfo is **20 guest bytes**: four 32-bit fields (small/large log2 LOD,
  signed aspect log2, format), followed by guest data pointer at16. Glide3 LOD
  numbering is ascending log2, unlike the old bridge's reverse enums.
- GrResolution is **16 guest bytes**. Query sizes/results must be measured in
  bytes and respect caller buffer capacity.
- Setup `2244–2282` selects window coordinates and XY@0, Z@8, Q@12, packed
  ARGB@16, ST0@24. Drawtri `37a0` allocates three **32-byte** temporaries at
  esp/esp+20/esp+40. It copies XY/Q/color, adds `0x08000000` to Z's bits and
  uses Q's bits plus `0x04000000` to multiply ST. For normal positive finite
  values those exponent shifts correspond to Z×65536 and ST×Q×256. The future
  bridge must verify these transformations at its boundary; it must not apply
  the old vertex's reciprocal-W/texture scaling a second time.
- The DLL's dimension tables cover powers of two 1..2048, but maximum accepted
  dimensions are queried from the wrapper. This is a capability dependency,
  not a rendered high-resolution-texture result.
- Partial uploader `2660–26ab` passes row start/end, this/large log2 LOD,
  aspect, format, mask and data pointer. Table upload is **two arguments**, and
  context close **one argument**, both different from Glide2. Formats, mip
  ownership, per-axis addressing and updates require their own tests before
  replacing the current atlas path.

## Win32/runtime integration gates

All 60 Win32 imports have declarations in the existing USER32/KERNEL32 headers.
That is not a semantic audit or proof of successful binding. In particular:

1. `DLL.write()` emits exports and relocated section arrays, **not** a running
   application loader. Guest sections (including zero BSS), every internal method,
   import tokens and entry/DllMain lifecycle must be registered together. The
   isolated synthetic import tokens start at 400a00; they must not be copied
   into the active application's independently allocated token namespace.
2. At native `1052/1058`, loader `1020` passes its saved module handle to
   GetModuleFileNameA, then searches backward for the directory separator to load
   sibling glide3x.dll. Existing kernel32.cpp only implements the executable case
   (hModule=0), and asserts on another module. THRASH_is calls loader at `1d68`;
   THRASH_init can call it at `1f03`. A real DLL handle/path contract is a known
   prerequisite; returning an invented executable path would hide it.
3. Thread/event/TLS/critical-section, environment/command line, file, memory and
   error/exception imports are present. Existing GetModuleFileNameW remains fatal,
   GetCommandLineW returns null, and VirtualQuery has limited mapped-region
   assumptions. Their actual consumers/branches need isolated initialization
   evidence before promising full Watcom CRT compatibility.
4. The window callback/message/event path described above must continue to make
   progress with the existing web threading model. No thread architecture or
   wait behavior was changed in this feasibility task.

## Reproduction and measured build results

Use the existing approved Capstone environment; do not install packages. The
output names below intentionally differ from the operational route. All commands
are generation/compilation only; **do not run the link probe as a game**.

```sh
local/modern-tools-py313/bin/python -B scripts/generate-modern-glide3.py \
  --dll local/resource-audit-egqtxajs/patch-files/drivers/nglide/voodoo2a.dll \
  --output build/modern-glide3-feasibility-v5

source "/Volumes/WD Black SN770 2TB/Development/emsdk/emsdk_env.sh"
export EM_CACHE="$PWD/local/emscripten-cache"
export EM_PORTS="$PWD/local/emscripten-ports"
emcmake cmake -S experiments/modern-glide3 -B build/modern-glide3-wasm-v1 -G Ninja \
  -DGLIDE3_PYTHON="$PWD/local/modern-tools-py313/bin/python" \
  -DGLIDE3_GENERATED_DIR="$PWD/build/modern-glide3-feasibility-v5" \
  -DNFS_EXISTING_CORE="$PWD/build/web-modern-texture-clamp/libnfs_core.a"
cmake --build build/modern-glide3-wasm-v1 -j 4
```

The completed generation directories already exist: select a **new** output name
and update the CMake path when repeating generation. The source manifest hashes
profile, contract, generator and emitted files; CMake verifies it at configure.
The core archive selection is explicit and used only for a structural link.
Omit NFS_EXISTING_CORE for an object-only build.

| Stage | Actual result |
| --- | --- |
| Generation | Complete emission: 12 C++ files + header; 21 unique unsupported CRT PCs explicitly retained. Final input/source/file hashes in build/modern-glide3-feasibility-v5/generation-info.json. |
| Compilation | All 12 experimental source units compiled to WASM objects using Emscripten **6.0.13**, C++17, O2/g2, pthread/SIMD/SSE2/SDL3, Wall/Wextra/Werror. |
| Link | modern_glide3_link_probe.js/.wasm linked against the existing core; no new stubs or ignored unresolved symbols. Probe retains registry, entry and code image references but never calls guest entry. WASM size 997,344 bytes in this build. Dynamic Glide/Win32 resolution is not tested by this link. |
| Driver initialization / first frame | **Not attempted or validated.** No host Glide3 library installed. |
| Active-route regression compile/link | Fresh separate build/web-glide3-control-regression: the complete Ninja game target compiled and linked successfully for the existing Modern/Glide2 route; existing staged resources used read-only. Not served or run. |
| Python regressions | **53 tests pass**, including the new profile, input/output integrity, ABI inventory, alternate-entry execution and this DLL's FDIV dispatch evidence. Existing generator/CRT/menu/video tests retained. |
| Existing technical WASM probes | web_textures_test and web_mipmap_test pass in Node, with their own technical main functions; no game main or GPU. |
| Launcher/state regression | check-web-launcher.cjs and check-web-fog-state.cjs pass in simulated environments; no browser. |
| Served artifact | HTTP 200 for main HTML and build-info; server PID80253 continues serving build/web-modern-texture-clamp. HTML matches the existing file and ID; no active artifact was rebuilt/replaced. |

Compiler warnings about pthread memory growth and the existing 456-MB resource
bundle are retained. Existing Python ResourceWarnings from generated-file handles
and the isolated mip probe's mprotect warnings remain visible; none is treated
as new visual or runtime validation. Logs and full PE/control-flow inventory are
ignored files under local/glide3-feasibility and the experimental generation.

## Next minimal increment

Build a **driver-only loader/ABI harness**, separate from the game: map the guest
image, allocate unique Win32 import tokens, register internal methods, represent
the real DLL handle/path and test the reviewed callbacks and initialization
boundary. Stop explicitly when the missing Glide3 library/contract is requested;
do not satisfy capability queries with invented success. If an unsupported CRT
PC is actually required, report that dependency before adding new CPU semantics.

Only after that gate should the separate backend implement truthful capability
queries and a real context, then the checked 32-byte vertex/clear/draw/present
subset needed for one frame. Texture/state fidelity and comparison with nGlide
remain later acceptance gates. No additional manual browser reproduction is
needed for the present translation-only result.
