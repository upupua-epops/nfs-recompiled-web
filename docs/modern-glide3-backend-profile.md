# Modern Glide3: virtual identity and capability providers

Historical identity gate. The subsequent [real-context preview](modern-glide3-context-preview.md) supersedes its no-context boundary and separates interface revision 3.00 from backend version 0.2. The functional game remains unchanged.

## Result and scope

The real translated THRASH_init now accepts the port's own virtual hardware
string, follows the DLL's generic identity route, and performs the related
framebuffer/memory queries. In the context-free Node harness these queries fail
without changing their output buffers. The next explicit boundary is
**grTexMaxAddress(TMU0)**, native call **60001995**.

No operational device, texture arena, resolution, context or drawing is supplied.
The controlled capability provider is used only by its labeled unit-test mode,
never by the actual THRASH initialization run. The functional main URL is intact.
No browser/game was executed, and no further clamp test is requested.

The user manually tested **nfs3-modern-texture-clamp-20261029T025113Z** and reported
no anomalies. This closes that manual request; it is not exhaustive validation of
all materials, cameras, circuits or addressing states, nor a new race claim.

## Explicit virtual profile

The single runtime identity source is
`experiments/modern-glide3/backend_profile.h`. It describes the interface provided
by this port, not the host GPU, browser, nGlide or a specific Voodoo card.

| Selector | Stable value | Interpretation |
| --- | --- | --- |
| GR_HARDWARE (a1) | `NFS WebGL2` | Virtual backend family; deliberately does not match a named Voodoo |
| GR_RENDERER (a2) | `NFS Glide3 WebGL2 (experimental)` | Port renderer identity, not a claim of completed drawing support |
| GR_VENDOR (a3) | `NFS Web Port` | Own implementation identity |
| GR_VERSION (a4) | `0.1 NFS-WebGL2 experimental` | Honest partial implementation version; does not claim Glide3.00 compatibility |
| GR_EXTENSION (a0) | Empty string | No optional Glide extensions advertised |
| Invalid selector | `ERROR` | Stable guest error string, with diagnostic; matches the released string-query fallback |

The profile ID is **nfs-webgl2-experimental-v1**. Hardware/renderer strings are
stable across catalog changes and initialization generations. They never expose
raw host VENDOR/RENDERER text or imply measured limits. The implementation
version is intentionally conservative: it must not be changed to 3.00 simply
to satisfy a consumer check while the required contracts are absent.

## What the pinned DLL does with identity

All observations refer to the same fingerprinted 69,120-byte Modern THRASH
Glide3x 1.3.0 DLL, SHA-256
`f15f4f574ddd94b057c7b6e43c17c290d12baf9f362d34004c488487033c689b`.
The new Python test verifies the records, strings and relevant instructions.

The loader has three direct GetString callsites: hardware at18ed, extensions
at19be and version at1dcc. No direct vendor/renderer consumers were found;
their coherent implementation as identity strings does not prove that no
indirect consumer could exist.

| Consumer | Code evidence | Behavior |
| --- | --- | --- |
| Hardware classification | 18b0..18d8 records, exact strcmp47c0 at1902 | `Voodoo Graphics` →10000, `Voodoo Rush` →101, `Voodoo2` →10002, `Voodoo Banshee` →103; every other name selects104 |
| Generic row output | 1910..1923 | Our identity selects bytes **4,1,0** at fd7c/fca8/fcc0. The real trace confirms these values; none is written directly by an adapter. |
| Behavior flags | 1faf, 212c, 2bdd/2c07 | fcc0 gates an optional legacy COM/window helper; fca8 changes a windowed-resolution path and acceptance of states6b/6c. These are behavior controls, not just UI labels. |
| Palette extension | 19ca..19e2, token `PALETTE6666` | A substring hit changes palette flag/type and later table upload argument at271f. Empty extensions leave this disabled. |
| Pixel-format extension | 19ee..1a07, token `PIXEXT` | A hit requests grSstWinOpenExt and enables additional mode candidates. No such extension is advertised or requested by our empty string. |
| Version suitability | 1dc7..1e53, ctype bit20 and strcmp47c0 against `3.00` | The driver locates the numeric part and compares text. Less-than gives score0, equal100, greater95. Our version starts with0 and compares lower. |

The hardware comparison is exact and case-sensitive. No fake identity was needed
to use the generic row. That row is a native driver assumption, not a capability
report from the port and not a rendered-parity result.

The actual translated comparison helpers are exercised separately: our hardware
matches none of the four names; empty extensions match neither token; a labeled
positive control string matches both; our version compares below3.00. The full
THRASH_is path with a real device has not been executed. Its static branch would
reject the current partial version if it were reached with a positive board
count. That limitation is deliberate and must remain visible before operational
integration, rather than being hidden by a compatibility-looking version string.

## String ABI, storage and lifetime

grGetString uses the checked stdcall ABI: one U32 selector, four argument bytes,
and a 32-bit **guest pointer** in EAX. It never returns a native C-string address.
`guest_identity_strings.h` owns a lazily allocated guest MemMap containing all
five strings and the ERROR fallback, including NUL terminators and padding for
the pinned CRT's word-at-a-time comparisons.

Pointers remain stable across repeated queries and Init/Shutdown/reinit. They
belong to the provider/application lifetime, like library constant strings;
the owning arena is freed before the application's MemMap is destroyed. The API
strings are immutable by contract; this does not claim host memory protection
inside WebAssembly. Tests check pointers, contents, termination, invalid selectors,
stable lifetime, native readers and scoped arena deallocation. No reference
resource is rewritten.

The released [Glide interface](https://raw.githubusercontent.com/sezero/glide/master/glide3x/h3/glide3/src/glide.h)
and [string/query implementation](https://github.com/sezero/glide/blob/master/glide3x/h3/glide3/src/diget.c)
are consulted for interface facts, not copied as implementation.

## Catalog states and coherent queries

| Provider category | Constructed here? | Devices/capabilities |
| --- | --- | --- |
| Harness without context | Yes, default for the real DLL run | Zero exposed devices, context not probed, operational=false; no positive device capability |
| Controlled test provider | Only in `--catalog-tests` | Labeled synthetic device records and byte budgets; contextVerified=false and operational=false throughout |
| Verified WebGL backend | No factory/provider yet | Reserved evidence category; requires an actual context and implemented virtual resource contracts. A JSON/probe result cannot promote a fixture into it. |

The catalog is owned by the environment and immutable once supplied. A positive
test catalog is constructed only inside the explicit catalog-test branch of
main. The real-init mode cannot select it. Its tests do not run THRASH_init or
pretend to validate a GPU. The default remains unprobed, not "WebGL unavailable".

When an available catalog is supplied in a test, Init selects device0, consistent
with released Glide initialization. With the default empty catalog, selection
stays -1. Invalid selection preserves the old selection. Shutdown removes the
current selection; a subsequent Init starts a new generation.

The related implemented query group is:

| Selector | Output / units | Successful return |
| --- | --- | --- |
| NUM_BOARDS (0f) | Exposed catalog count; legal before Init | 4 output bytes |
| NUM_FB (11) | Virtual framebuffer **chip count**, not color-buffer count or WebGL draw-buffer limit | 4 output bytes |
| MEMORY_FB (0c) | Provider's available virtual framebuffer budget in **bytes** | 4 output bytes |
| MEMORY_UMA (0e) | Provider's virtual unified-memory budget in **bytes**, if supported | 4 output bytes |

Each requires exactly four output bytes in a live mapped range. Device-specific
queries additionally require an initialized, selected device and a supplied
capability. Failure returns0 and leaves the buffer untouched; a supplied value0
is distinguishable from unavailable data because success returns4. The API never
uses WASM heap size, host texture dimensions or guessed VRAM as these budgets.

Controlled records are validated for the supported test profile, including chip
count1/2 and nonnegative signed-32-bit budgets. One fixture supplies an8-MiB
framebuffer and no UMA; another checks supported zero. These are tests of query
units/ownership, not measured or operational graphics capabilities. MAX_TEXTURE_SIZE,
other unimplemented queries and all unimplemented graphics entries remain fatal.

## Actual real-DLL execution reached

```text
one harness thread/context; real CRT/DllMain returns1
56 interface entries resolved; incomplete entries still fail explicitly
Init and callback registration
NUM_BOARDS twice: count0, returnedBytes4
GetString(HARDWARE): "NFS WebGL2"
native generic classification: class4, routing1, compatibility0
NUM_FB / MEMORY_FB / MEMORY_UMA: returnedBytes0, outputs unchanged
native fallback memory-policy1 (not a budget supplied by the port)
grTexMaxAddress(TMU0): explicit fatal missing contract at60001995
```

No device is selected. THRASH's previously verified selectdisplay/count flow
still enters discovery with zero boards; its own failure/fallback branches
explain continued execution. No artificial success, capability value, native
branch patch or generated-C++ edit was used to get past this point.

Extensions/version are implemented and technically tested but not reached in
this real initialization before the texture-address boundary. No pending CRT
instruction was reached. That is not evidence that those instructions are
unreachable in other paths. No race, menu, frame or audible quality was tested.

## Next minimum contract and context opening

grTexMaxAddress cannot be implemented by returning a host texture dimension or
an arbitrary large integer. It needs a selected device and a coherent virtual
TMU address interval, paired grTexMinAddress, budget, alignment and ownership
rules that agree with future source/upload operations. This task implements
none of that texture storage. A WebGL context alone would not define the interval.

Operational progress also requires a verified backend provider. A focused Safari
capability probe can later supply actual context attributes and dimension/format
limits; those limits must be intersected with implemented virtual contracts and
must not be copied directly into Glide memory/identity queries. WebGL2 context
creation and actual attributes are specified separately by
[Khronos](https://registry.khronos.org/webgl/specs/2.0.0/).

The subsequent opening contract, **not implemented here**, is:

- grSstWinOpen: U32 window, resolution enum, refresh enum, color format, origin,
  color-buffer count and auxiliary-buffer count; seven four-byte arguments;
  returns a nonzero owned guest GrContext_t token only on real success, zero
  on failure. No native SDL/WebGL pointer may escape into the guest.
- Pinned native call2177 pushes window/resolution plus refresh0, color-format0
  (ARGB), origin0 (upper-left), and the caller's color/aux counts. Optional
  WinOpenExt remains disabled because PIXEXT is not advertised.
- Validate selected device, mode mapping, actual backing dimensions, format,
  buffer/depth requirements, owner thread, canvas/proxy ownership and partial
  failure cleanup. Preserve the existing window/canvas fixes; do not silently
  stretch, choose another resolution or change the functional build.
- grSstWinClose takes the owned context token; teardown must release its actual
  resources and current-context association. Resolution enumeration must describe
  that implemented contract, not a synthetic list used to bypass discovery.

Recommended next increment: define the real-provider/virtual-TMU contract and
prepare only the focused context-capability evidence needed to support it. Keep
the current explicit boundary until those prerequisites are satisfied. No probe
or preview was published here because Node already establishes this boundary;
the main URL remains untouched.

## Checks and files

Generation: build/modern-glide3-identity-generation-v1, 14 emitted files with
unchanged PE/hash/collision checks and 21 explicit unsupported CRT PCs. Build:
build/modern-glide3-identity-wasm-v1, Emscripten6.0.13, O2/g2, pthread/SIMD/SDL3,
Werror, linked to the unchanged shared core. No tools were installed.

The checker runs six successful Node/WASM modes (modules, ABI, TLS, lifecycle,
identity, controlled catalog) and two separately expected failures (unsupported
capability query and the real THRASH boundary). It asserts that no fixture source
or positive device selection leaks into real-init. **57 Python tests** include
the pinned identity records/extension/version/query callsites. Existing API,
memory and configuration regressions run outside the browser; unchanged shared
source/core hashes distinguish these from a new game validation.

Reproduce generation with the existing generator and --harness-control-generation,
using a NEW ignored directory; configure the experimental CMake target with that
directory, the approved Python and existing shared-core archive as in the prior
reports. Then build modern_glide3_loader and run:

```sh
node scripts/check-modern-glide3-harness.cjs build/modern-glide3-identity-wasm-v1
```

Logs are separate under local/glide3-feasibility/identity. The loader and lifecycle
artifacts remain available. No generated JS/WASM/C++ was edited manually.

Implementation changes: backend_profile.h and guest_identity_strings.h (new),
glide3_environment.h, loader_harness.cpp and contracts.json under the experiment;
scripts/glide3_harness.py and check-modern-glide3-harness.cjs;
tests/test_modern_glide3.py. Documentation updates record clamp's scoped result
and link the new gate. Shared runtime, rendering, launcher, assets, persistence
and server code are unchanged. No commits or push are made.
