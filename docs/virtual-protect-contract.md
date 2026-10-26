# VirtualProtect: explicit unsupported protection contract

This state was saved and pushed as
**2f6ae2da8f9922db5eeb97a22aa418bd7f84176a**, **Correct VirtualProtect failure
semantics for the web runtime**. The later active build and user-data
persistence checkpoint are documented in [local storage](local-storage.md); the
VirtualProtect limitations described here remain unchanged.

Geometry checkpoint **0f4cd84b4774dc599cd49b0c1274920276e8f7cb**, titled
**Fix web window geometry and preserve display aspect ratio**, was pushed
normally to `origin/port-web` before this work. The remote hash was checked;
origin is `https://github.com/upupua-epops/nfs3-web.git`. The user's geometry
validation concerns preserved proportions on Safari resize only. This follow-up
is saved by the user-authorized checkpoint **Correct VirtualProtect failure
semantics for the web runtime**; its separate manual evidence is recorded below.

## Required contract and decision before implementation

Microsoft's [VirtualProtect contract](https://learn.microsoft.com/en-us/windows/win32/api/memoryapi/nf-memoryapi-virtualprotect)
requires committed pages in one reservation, includes every page touched by
the byte range, returns the previous protection of the first page through a
valid output DWORD on success, and fails without changing protections if the
request cannot be applied. See also [protection constants](https://learn.microsoft.com/en-us/windows/win32/memory/memory-protection-constants)
and [VirtualQuery](https://learn.microsoft.com/en-us/windows/win32/api/memoryapi/nf-memoryapi-virtualquery).

The current runtime has allocation ownership and translated image sections,
but **no guest page-permission state or access checks**. Its generated accesses
use the guest linear-memory base directly. Emscripten's mprotect syscall returns
zero without applying native permissions. A bookkeeping label would neither
prevent writes nor deliver access violations/guard exceptions, implement COW,
or execute newly written x86 instructions. No inspected VirtualProtect consumer
needs old-protection bookkeeping or queries its result. Introducing a second
permission model is therefore unnecessary for this scoped correction.

Chosen supported behavior: **validate the request and fail explicitly**. No
protection transition currently succeeds, including a valid READWRITE request;
there is no invented constant oldProtect and no success implying enforcement.
This is removal of fake compatibility, not a full implementation of Win32 virtual
memory or software-renderer validation. A future proven consumer of logical
protection metadata would require an explicit shared MemMap/VirtualQuery model
and its own tests; native or exception-based guarantees would still be absent.

- Valid known protection requests return FALSE / ERROR_NOT_SUPPORTED (50),
  including readonly, guard, no-access, COW, executable and cache modes.
- Zero size, 32-bit interval overflow and malformed protection combinations
  return ERROR_INVALID_PARAMETER (87).
- A missing/unmapped/overflowing output DWORD returns ERROR_NOACCESS (998).
- A target outside one known live mapping, in an image gap, freed, or spanning
  independent allocations returns ERROR_INVALID_ADDRESS (487).
- On **every** failure, the output value, target bytes and mapping state remain
  unchanged. Errors are observable through the existing thread-local last error.
  The first 16 calls log arguments, result/error and the no-change limitation.

These are checks within the runtime's supported mapping representation, not a
promise to reproduce every Windows validation precedence/error combination.
The range helper accepts a complete range inside one existing MemMap or one
translated Section; it does not emulate reserved/uncommitted address space,
mapped-view sharing, cross-section PE reservation semantics or guest permissions.
Unaligned addresses are accepted within such a mapping. Dynamic mappings are
4096-byte page allocations, so a two-byte page-boundary interval covers both
pages; crossing its allocation end is rejected. An output DWORD must be fully
inside one mapping, even when unaligned. It is never dereferenced by this failing
API. No mprotect, JS/WASM-generated-file edit or per-access check was added.

## Consumers checked against the available binaries

The existing local Capstone environment and PE parser were reused; no tool was
installed. Import-call instructions were checked against the pinned PE inputs,
accounting for DLL relocation. All imported VirtualProtect references in the
translated modules are in the **original softtria.dll**, not the Modern EXE or
Glide driver. The exported `sub_a9caa0` is an import thunk; no direct generated
call to that thunk was found. Static import/call inventory is not proof that an
arbitrary computed/GetProcAddress path cannot exist.

A raw IAT-operand scan of initialized sections confirms those two sites. A
third apparent occurrence at `0xaa17c8` comes from asking the PE parser for raw
bytes of `.bss`, whose file pointer is zero; that aliases the start of the file.
The translator initializes this section with zeros. It is not another code
consumer and was not added as a destination or translated as instructions.

| Consumer | Arguments, result and dependence |
| --- | --- |
| `softtria::sub_a62180`, VirtualAlloc at `0xa62307` | NULL address, size from GetSystemInfo.dwPageSize (4096 in this runtime), type 0x3000, protection 4. Stores block base at `0xa9fc50`, fills descriptor fields. |
| Same function, VirtualProtect at `0xa623c5` | Same base and page-size interval, PAGE_READONLY (2), output in a local guest stack slot. Following POP EDI / JMP `0xa621c0` do not test EAX or read the old-protection output. The continuation changes EAX via a different API and returns a separate status. |
| EXE `sub_501110` at `0x50114b`; `sub_4e1ae4` at `0x4e1b4d` | Dynamic-size NULL-address allocations, type 0x3000, protection 4. Matching releases use zero size / MEM_RELEASE. No demonstrated protection transition dependency. |
| CRT allocation helpers `sub_515558`, eacsnd `sub_a593d4`, softtria `sub_a967f8`, Glide `sub_aa9358` | VirtualAlloc sites `0x5155a4`, `0xa5940c`, `0xa96844`, `0xaa93a4`: NULL address, computed size, MEM_COMMIT (0x1000), PAGE_EXECUTE_READWRITE (0x40); test allocation failure. Existing VirtualAlloc ignores these protection flags; this task does not claim native execution permission or dynamic-code compatibility. |
| CRT stack-range helpers `sub_51ec20`, eacsnd `sub_a5801a`, softtria `sub_a97e70`, Glide `sub_aab710` | VirtualQuery at `0x51ec36`, `0xa58030`, `0xa97e86`, `0xaab726`: request 28-byte MEMORY_BASIC_INFORMATION for a guest stack address. Read BaseAddress, AllocationBase and RegionSize; the inspected continuation does not read Protect. |
| CRT release helpers `sub_5241fc`, eacsnd `sub_a596d5`, softtria `sub_a9865c`, Glide `sub_aabeac` | MEM_RELEASE (0x8000), size zero, base in EAX; test the return before updating allocation-list metadata. |

No FlushInstructionCache, VirtualLock or VirtualUnlock import was found in the
four inspected modules. No demonstrated VirtualProtect-dependent guest SEH,
guard-page callback or self-modifying-code path was found. Absence of an observed
dependency is not proof that every CRT/driver branch works.

VirtualAlloc/VirtualFree/VirtualQuery remain their existing limited APIs. The
controlled fixture covers their ordinary allocate/query/release interaction,
not all flags or malformed inputs. In particular, VirtualAlloc's ignored flags,
VirtualFree's existing assignment in its release-type assertion and permissive
address handling, and VirtualQuery's fixed READWRITE metadata/limited validation
are **not** presented as corrected by this task. Because VirtualProtect never
changes permissions, it introduces no stale-query/new-permission inconsistency.
These limitations require separate consumer-driven work if those modes matter.

## Code and controlled before/after evidence

- `src/lib/winapi/kernel32.cpp`: validated explicit failure, appropriate scoped
  errors, preserved output and bounded worker-compatible logging.
- `include/winapi/kernel32.h`: retain the output as Packed<DWORD> until validated;
  this preserves the four-DWORD stdcall ABI and avoids forming an invalid host
  pointer through the generic pointer unpacker.
- `include/lib/memmap.h` / `src/lib/memmap.cpp`: read-only range validation under
  the existing MemMap lock, using live allocations and the original Section
  descriptors retained from init; clear these descriptors on fini. No parallel
  allocator or permission registry, and no translated-access overhead.
- `tests/web_memory_protection.cpp`, CMake and the build script: focused probe
  included in the normal Modern API test targets.

A standalone fixture linked the **preserved geometry library** with its matching
pre-change API header. The real previous VirtualProtect returned TRUE for a
valid READONLY request while leaving sentinel oldProtect=0x12345678 unchanged;
it also returned TRUE for NULL/zero/malformed arguments. Result:
MEMORY-BASELINE-BROKEN-CONTRACT-CONFIRMED, explicitly not a contract pass.

The corrected fixture invokes the actual stdcall wrapper using a guest stack.
It checks the software caller's allocation/protect shape, return/stack cleanup,
all base protection constants and guard rejection, unaligned/page-crossing ranges,
zero/overflow sizes, null/unmapped/partial output, image sections/gaps, aliases,
freed/reused allocations and adjacent independent allocations. Sentinel output,
all target bytes and VirtualQuery data remain unchanged on failure. Ordinary
writes still work, intentionally demonstrating the absence of enforcement.
The fixture does **not** execute the translated software initializer or renderer.

Debug and Release report MEMORY-PROTECTION-CONTRACT-PASS / PROBE-EXIT:0. Modern
API/real-PE, controlled DirectSound lifecycle, timers and PlaySound regressions
also pass. Audio probes use dummy audio and do not validate audibility. Logs,
baseline artifacts, PE-consumer inventory and build evidence are ignored under
`local/virtualprotect-audit/`. The geometry build and local reference inputs
remain intact.

## Build and browser validation

New Release build: **nfs3-modern-memory-protection-20261025T225125Z**, directory
`build/web-modern-memory-protection`. Release -O3/-g2, assertions 1, existing
MMX/FPU/performance settings unchanged; Debug remains a separate directory.
No CRT translation or generation inputs changed. Runtime/972 packaged assets and
launcher build-coherence checks pass independently of game main.

```sh
source "/Volumes/WD Black SN770 2TB/Development/emsdk/emsdk_env.sh"
NFS_WEB_MODE=debug bash scripts/build-web.sh
node scripts/run-web-probe.cjs build/web-modern-debug/web_memory_protection_test.js
python3 scripts/serve-web.py --directory build/web-modern-memory-protection
# http://127.0.0.1:8001/nfs3hp.html
```

Use the explicit Release directory to repeat this exact build; the standard
build script gives a rebuilt Debug/performance artifact its own ID. Only the
identified project server was restarted, on the same fixed port 8001. No unrelated
process was stopped.

Real Safari 26.2 executed game main with matching page/server/WASM/worker IDs,
SDL/WebGL2 presentation, and the visible Game Setup menu. Canvas/client were
640x480 and CSS 800x600 at DPR 2. Native trusted Escape opened the exit dialog,
another Escape canceled it, and ArrowDown changed the visible selection. No
race or multiplayer mode was activated. Start used a DOM diagnostic click;
this does not validate native Start delivery or audio activation/listening.
There were no recorded aborts, assertions or fatal exceptions in these captures.
The newly linked geometry probe also passed in Safari: actual framebuffer corner
pixels, supported size/origin transitions, CSS scaling and synthetic SDL pointer
mapping. That remains a technical probe, not native game-pointer/race validation.

**No VirtualProtect call was logged during the captured actual-game startup/menu
run.** Its arguments/error behavior were exercised by the technical fixture,
not by that game's software consumer. Generated data/translation inputs remain
unchanged. At the final source/build audit, no project dependency among 1,520
entries for 149 engine objects was newer than its object; the local review
records the relevant source SHA-256 values and artifact hashes. This is local
build traceability, not an immutable source manifest embedded in the artifact.

Manual checks for this newly rebuilt artifact: verify the ID, start normally,
navigate/edit the name with real input, check proportional display on resize,
and select a car/course. The user may enter/complete a race and evaluate sound;
automation does not complete races and metrics do not establish audible quality.
Download the log before reloading. None of these checks validates the unexercised
software driver or protection-triggered exceptions.

The user subsequently confirmed successful startup, navigation, name input,
race entry, driving and audio for this exact build. No completed race was
reported. The accompanying summary describes about 78 seconds, matching build
IDs, no recorded fatal error and zero counted audio shortages, with known file
probes still present. No new log attachment path was available for a fresh file
audit; see [manual validation](manual-validation.md) for attribution and limits.
The software consumer remains unexercised. Before this checkpoint, recorded
source SHA-256 values and all four artifact hashes were checked again; the
already passing technical checks above were not duplicated or replaced.

## Remaining issues

- VirtualProtect is now explicitly unsupported, not a silent success; software
  initialization/execution and any future logical/enforced permission dependency
  remain unvalidated. Other virtual-memory APIs retain the limitations above.
- 60 CRT sites (LES/FNSAVE/FRSTOR/INT) still terminate explicitly if reached.
- MEMFS saves/settings remain temporary; persistence is not implemented.
- PlaySoundA remains the resident asynchronous PCM subset. Other forms and broader
  conditional DirectSound methods are not newly validated; see the audio audit.
- Conditional HUD menu references, file-error context, sticky intro metric labels
  and broader input/mode coverage remain as documented in the functional audit.
- The manual driving/audio sample does not establish a complete race for this
  build; previous completed races remain attached to their own builds/sessions.
