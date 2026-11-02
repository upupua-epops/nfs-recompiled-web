# Modern Glide3: isolated loader and ABI gate

This report records the preceding loader-only gate. The subsequent
[lifecycle/query gate](modern-glide3-lifecycle.md) now passes grGlideInit and
stops at grGetString(GR_HARDWARE). Its build/log paths are separate; the old
loader artifact remains available. The current checker targets the newer gate.

## Observed result

The pinned Modern THRASH Glide3x **1.3.0** DLL now runs its actual translated
PROCESS_ATTACH/Watcom CRT in Node/WASM, returns **1** from DllMain, retains its
module handle, then enters the exported THRASH_init. Its sibling-module loader
resolves all **56 diagnostic entries** and stops at its first Glide3 call:

```text
[driver-init] DllMain returned=0x1, savedModule=0x20001; calling THRASH_init
[glide3-missing] _grGlideInit@0 parameters= esp=0x111efb8 args=
modern_glide3_thrash::sub_1001eb0 -> sub_1001020 -> failGlide<0>
No Glide3 operation executed; no success returned.
```

The CALL is at native **600010e7**, guest **010010e7**. grGlideInit has no
arguments and returns void. The diagnostic abort is expected and tested; it is
not a completed THRASH initialization, a context, frame, menu or visual result.
The 21 pending CRT PCs were **not reached in this run**; they remain fatal and
are not thereby proven unreachable in other paths. No game or browser was run.

The input remains 69,120-byte PE32 x86 voodoo2a.dll, SHA-256
`f15f4f574ddd94b057c7b6e43c17c290d12baf9f362d34004c488487033c689b`,
under `local/resource-audit-egqtxajs/patch-files/drivers/nglide/`. Input hashes
are checked on generation and again against the image embedded by CMake. No
reference file, current staged resource or served artifact is modified.

## Mapping, registration and collision boundary

The experimental profile/library remains **modern_glide3_thrash.dll**, never
voodoo2a.dll or glide2x.dll. The generator now optionally emits a private
`harness_bindings.h` in ignored output. It describes:

- The existing loader's relocated sections at base **01000000**, their copied
  bytes and zero BSS. Runtime assertions compare all **1,607 HIGHLOW cells**, all
  **60 IAT slots**, BSS, and register all **514** method entries. Export aliases
  use the existing Library registry; the DLL's 34-export source remains intact.
- Unique guest import tokens beginning **70000000**, outside executable/data,
  heap and the operational import-token range. They are generated with their
  actual Win32 typed wrappers; no guessed uniform function signature is used.
- The 21 operational image ranges, independently extracted from the verified
  current generation, reserved with **zero-only guards** before constructing
  the guest heap. No operational game/DLL bytes or methods are executed.

Static collision checks reject overlapping sections, duplicate method/token
addresses, operational-method collisions and import tokens inside image ranges.
The operational image ends at **00ab8600**; the experimental sections reach
**01016600**. Runtime registerMethod assertions also reject existing host-library
token collisions. The collision report pins the control generation's manifest;
verification rechecks that generation and its hashes before building.

This does **not** make 01000000 a hot-load address in the running game. The
operational heap can occupy that address already. A future combined variant must
map the union of images before MemMap creates its heap and combine import/method
allocation coherently. The harness tests that reservation strategy without
loading the game. It never overlays an existing heap or changes the current
application's constructor.

The native INT3 trap, reviewed data boundaries and alternate entries 48ca/48ff
remain as established by the feasibility gate. Existing alternate-entry and
mixed-jump regressions pass; no shared instruction generator changed.

## Real module identity and GetModuleFileNameA

Verified `bindLibraryPath` bindings now retain their logical Win32 filename.
LoadLibraryA captures that filename in its LibraryHandle. GetModuleFileNameA
retrieves the path of that live handle, rather than returning a constant DLL
path or rejecting every DLL. A fully qualified logical path is independent of
the host's /reference or /game mount.

For this image the captured path is **C:\drivers\nglide\voodoo2a.dll** (30
characters). Main-module handles 0/1 retain their main executable identity.
GetModuleHandleA can find the loaded image by full path or case-insensitive
basename, even when the experimental registry intentionally has a different
name. Prefer full paths when several drivers share a basename.

The supported GetModuleFileNameA contract is the bounded, terminated current
[Win32 contract](https://learn.microsoft.com/en-us/windows/win32/api/libloaderapi/nf-libloaderapi-getmodulefilenamea):

- Complete result: character count excluding NUL, including the C:\ prefix.
  The previous main-module implementation omitted the prefix from its count.
- Insufficient capacity: at most nSize-1 characters plus NUL, return nSize and
  ERROR_INSUFFICIENT_BUFFER (122). Capacity zero returns zero/error122 without
  writing. The XP-specific unterminated truncation behavior is not emulated.
- Invalid/closed or unidentifiable image handle: zero/error6. Null destination
  with positive capacity: zero/error87. Success preserves last error.
- No filename is invented for an unbound built-in library. Ambiguous verified
  image paths are not guessed. Existing per-LoadLibrary resource handles remain;
  this task does not implement a general reference-counted Windows PE loader or
  automatic DllMain attach/detach in LoadLibrary/FreeLibrary.

Observed CRT requests use capacities 260 and 520, including the real DLL handle;
the driver loader requests 260. They obtain complete paths and do not depend on
the XP truncation quirk. Module tests cover main, DLL and sibling identities,
case-insensitive handle lookup, exact-fit/truncation/one-byte/zero buffers,
sentinel preservation, null destinations, closed/invalid handles, and rejection
of an unrelated unbound path sharing the DLL basename.

## Two runtime prerequisites demonstrated during execution

### TLS, confined to the experiment

The first attempt stopped at the existing fatal TlsAlloc in kernel32.cpp. The
actual chain was DllMain 4342 -> CRT 4ab0 -> 6418 -> imported TlsAlloc at 6426.
Four experiment-only adapters now provide real process/thread TLS semantics;
the operational kernel32 TLS stubs are unchanged.

`tls_runtime.h` maintains 64 process slots, opaque **guest** pointer values and
explicit guest-thread context lifetime, under a mutex. Allocation initializes
storage to zero; exhaustion returns FFFFFFFF/error8; release invalidates a slot
and clears values before reuse. GetValue clears last error on success so zero
is distinguishable from failure, following the
[TLS allocation](https://learn.microsoft.com/en-us/windows/win32/api/processthreadsapi/nf-processthreadsapi-tlsalloc)
and [retrieval](https://learn.microsoft.com/en-us/windows/win32/api/processthreadsapi/nf-processthreadsapi-tlsgetvalue)
contracts. SetValue takes Packed<void>, not an unpacked native pointer. No data
allocation or ownership is inferred from an opaque TLS value.

Tests explicitly interleave two registered guest contexts, check exhaustion,
invalid indices, free/reallocate, zero/error distinction and reused-context
cleanup. This is an actual stateful service, not a test double that returns a
fixed successful slot. It is a limited 64-slot implementation; child guest-thread
lifecycle integration and host-thread stress have not been validated. A future
game integration must install context start/retirement hooks for every thread.

### Guest thread identity, shared fix

With TLS working, GetCurrentThreadId returned **0** because runThread had never
initialized its intended FS+4 field. The Watcom lock path at 6313 compared zero
to its initial zero owner, skipped lock initialization, incremented recursion,
then 638b invoked LeaveCriticalSection with a null pointer. The saved baseline
log and symbolized failure show this sequence, not an unsupported CRT opcode.

runThread now fills FS+4 with **Thread::currentThreadId()**, the existing runtime
identifier already used by Mutex ownership and SDL guest threads. It leaves FS+8
as the execution-context lock. No new thread numbering scheme, timing change or
lock bypass was added. The corrected trace reports nonzero ID, initializes and
enters actual critical sections and completes DllMain. The module test asserts
that the guest ID is nonzero and equals the existing runtime ID.

## ABI evidence and its limits

Every actually reached Win32 import uses Wrapper<its own function type>. The
harness records raw incoming arguments, returned EAX and verifies exact stdcall
stack consumption plus preservation of EBX/ESI/EDI/EBP. Void calls do not have a
meaningful EAX return claim. DllMain is called with handle/reason/reserved and
three stack arguments, with nonzero nonvolatile-register sentinels. Its return
and saved handle are checked before THRASH_init. VirtualQuery's guest
MEMORY_BASIC_INFORMATION packing is asserted at **28 bytes**.

Separate `--abi` tests use explicitly labeled doubles:

- Actual translated module callback 1010 returns 1 and pops 12 argument bytes.
- Actual callback 1880 consumes EAX=message and EDX=fatal, preserves ECX and calls
  a two-stack-argument report double with severity 0/2, which pops eight bytes.
- A separate typed double tests guest-pointer/float32/alpha8 argument unpacking,
  unsigned return packing, stack cleanup and nonvolatile registers.

These tests do not substitute assignments for real DllMain initialization and
are not installed in `--real-init`. Callback 2390's window/message/event route
is still only statically inspected. Glide3's vertex, texture and LFB structures
have not been exercised by this gate; no drawing occurs.

The real run reaches VirtualAlloc/Query, thread identity, standard handles,
environment/version, ANSI module paths, command-line queries, TLS, critical
sections, OEM/code-page queries, events and library/procedure lookup. Existing
MultiByteToWideChar requests with code page1/flags1 return zero and GetCommandLineW
returns null; the CRT continues. This is not full Unicode/CRT compatibility.
Unsupported instructions, unknown methods and unavailable graphics remain fatal.

## Diagnostic Glide3 boundary

The harness binds a host **fail-fast diagnostic provider** named glide3x.dll to
the real sibling path. The sibling nGlide file is embedded solely for checked
path existence/identity; none of its machine code is translated or executed.
All 56 entries point to fatal adapters described by contracts.json. Resolving
those addresses is not a claim that any of their contracts are implemented.

At the first invocation the adapter reports its name, parameter schema, argument
words and a symbolized WASM/translated C++ stack, then aborts. It never returns
success, writes capabilities, produces a context or submits drawing. The stack
buffer lives on the heap: an early diagnostic version exhausted the probe's
default 64-KiB WASM stack by using a 64-KiB local array. No stack limit was raised
and no guest recursion was masked.

## Reproduction and tests

Use the existing approved Python/Capstone and Emscripten; no packages were added.
Select a **new** generation directory when repeating generation. The current
completed one is build/modern-glide3-loader-generation-v4.

```sh
local/modern-tools-py313/bin/python -B scripts/generate-modern-glide3.py \
  --dll local/resource-audit-egqtxajs/patch-files/drivers/nglide/voodoo2a.dll \
  --harness-control-generation build/modern-fog-menu-v2/disassembly_modern \
  --output build/modern-glide3-loader-generation-v4

source "/Volumes/WD Black SN770 2TB/Development/emsdk/emsdk_env.sh"
export EM_CACHE="$PWD/local/emscripten-cache"
export EM_PORTS="$PWD/local/emscripten-ports"
# Rebuild the shared core in the separate control directory after source changes.
cmake --build build/web-glide3-loader-core --target nfs_core -j 5
emcmake cmake -S experiments/modern-glide3 -B build/modern-glide3-loader-wasm-v1 -G Ninja \
  -DGLIDE3_PYTHON="$PWD/local/modern-tools-py313/bin/python" \
  -DGLIDE3_GENERATED_DIR="$PWD/build/modern-glide3-loader-generation-v4" \
  -DNFS_EXISTING_CORE="$PWD/build/web-glide3-loader-core/libnfs_core.a" \
  -DGLIDE3_BUILD_LOADER_HARNESS=ON \
  -DGLIDE3_REFERENCE_DIRECTORY="$PWD/local/resource-audit-egqtxajs/patch-files"
cmake --build build/modern-glide3-loader-wasm-v1 --target modern_glide3_loader -j 4
node scripts/check-modern-glide3-harness.cjs
```

For a fresh shared-core directory, configure it with emcmake from the repository
root, Release, NFS3_MODERN_DISASSEMBLY_DIR pointing to the verified operational
generation and NFS_WEB_API_TESTS=ON. This does not select the experimental driver
for the game. The harness does not include nfs3hp_main or game executable code.

Verified results:

- Generation: 12 driver C++ units + two private headers, 21 fatal CRT PCs retained.
- Compilation and link: Emscripten 6.0.13, O2/g2, pthread/SIMD/SDL3, Werror;
  separate executable and freshly rebuilt core. No ignored undefined symbols.
- Harness: modules, ABI and TLS modes exit0; real-init exits nonzero **only at
  the expected missing grGlideInit**, with 56 lookups and symbolized stack.
- **55 Python tests pass**, including existing generator regressions, alternate
  entries and new operational-layout/collision checks.
- Shared-code regressions: Modern API, memory-protection and configuration probes
  pass in Node. The operational Modern/Glide2 game target compiles and links in
  the separate control directory; it is not served or executed.
- Existing mprotect, memory-growth and resource-bundle warnings remain visible;
  none is interpreted as graphics validation.

Logs are ignored under local/glide3-feasibility, notably
checked-loader-modules.log, checked-loader-abi.log, checked-loader-tls.log and
checked-loader-real-init.log. Early failed attempts are retained separately.

## Next contracts, in order

1. **grGlideInit, grErrorSetCallback, grGlideShutdown**: establish an actual
   backend lifecycle and checked guest callback ownership. The next instruction
   after Init pushes callback1880 and invokes grErrorSetCallback at native10f2.
   Do not implement Init as a success-only no-op to get past this gate.
2. **grGet + grSstSelect**: THRASH_init calls selectdisplay at1f35; its first
   query at1e6a requests GR_NUM_BOARDS (0x0f), four output bytes, then selects an
   existing board. Only advertise an actually available backend.
3. **grGetString and remaining truthful capability queries**: hardware at18ed,
   buffer/memory queries at1939/1955/1975, limits, texture addresses and resolution
   enumeration. Define these from implemented WebGL2 resources, not desired maxima.
4. **Real context and vertex/clear/present contracts**, then texture/state/draw
   work, each in the separate variant. The current gate authorizes none of that
   implementation and makes no first-frame claim.

The served build remains **nfs3-modern-texture-clamp-20261029T025113Z**, port8001.
The user has since tested clamp and reported no anomalies; exhaustive material
coverage is not claimed and no further clamp test is requested. No new game build was staged; no browser,
menu interaction, race, nGlide/D3D9 implementation, commit or push occurred.

## Files changed in this gate

| Area | Files |
| --- | --- |
| Shared runtime | include/lib/library.h, include/lib/winapp.h, src/lib/winapp.cpp, src/lib/winapi/kernel32.cpp |
| Experiment | experiments/modern-glide3/CMakeLists.txt, loader_harness.cpp, tls_runtime.h |
| Generation | scripts/modern-glide3-profile.json, modern_glide3.py, generate-modern-glide3.py, glide3_harness.py |
| Tests | tests/test_modern_glide3.py, scripts/check-modern-glide3-harness.cjs |
| Documentation | docs/modern-glide3-loader-harness.md, docs/modern-glide3-translation-feasibility.md |

The preceding clamp, mipmapping and other pending changes are preserved. Shared
source fixes have been compiled/tested in the separate control build, not
retroactively inserted into the artifact the user is currently testing.
