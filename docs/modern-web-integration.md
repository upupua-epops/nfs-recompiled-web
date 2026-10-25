# Modern Patch 1.6.1: isolated web integration

Historical investigation record. Modern is now the only active target, served
at the main URL. Use [the active Modern guide](modern-active-development.md)
for current commands and limitations; original-serving and preview instructions
below describe the earlier stages.

Latest continuation: [Modern race-loop stack diagnostics](modern-race-stack-diagnostics.md).
The stack correction passes a stationary partial
race observation through HUD 1:44.31 in Safari 26.2 after correcting recursive
translation of local loop branches. The user subsequently completed a full
Modern race without problems in Safari 26.2 with delivery preview
`nfs3-modern-stack-fixed-20261025T132916Z`; see [manual validation](manual-validation.md).
This validates the user's tested run only, not every configuration or CRT path.
[Startup diagnostics](modern-startup-diagnostics.md) records the
earlier menu and native `JMG` text-input checks. The older results below document
the preceding integration attempt.

## Saved functional baseline

Before changing any project files, checkpoint
`65c8bc2f86c0132a1b334e936de95cc4217717ce` was committed with the exact message
**Stable single player with base version** and pushed normally to
`https://github.com/upupua-epops/nfs3-web.git`, branch `port-web`.
It includes the previously uncommitted resource analysis and player-name fix.
No additional integration commit or push has been made.

The user manually completed an original-game race in Safari 26.2 with
`nfs3-perf-20261024T205132Z`, and subsequently confirmed that name typing works.
Those observations do not validate Modern Patch or other race configurations.
The original server/build `nfs3-perf-20261024T215044Z` remains available on
**http://127.0.0.1:8001/nfs3hp.html**. Its HTML/JS/WASM/data hashes were preserved.

## Reference and reuse boundary

Examined [codepdbh/NFS3-HP-AndroidEvolved at
78ff74cce72a82620ab08a1d9fb79fcdb9fe3aa7](https://github.com/codepdbh/NFS3-HP-AndroidEvolved/tree/78ff74cce72a82620ab08a1d9fb79fcdb9fe3aa7),
in a separate ignored checkout:
`local/modern-reference-uc7xvyer/source`. Read `disassemble_nfs3hp_modern.py`,
`ANDROID.md`, `CMakeLists.txt`, translator changes, runtime changes and attribution.
No applicable AGENTS.md was found. Android/NDK/SDL2 instructions are not web
platform requirements; no Neo Geo/ngdevkit requirements apply either.

The fork credits motor-dev/nfs-recompiled and Evgeny Vrublevsky (VEG). It has no
general LICENSE/COPYING/NOTICE grant in the examined checkout; bundled SDL2 and
sse2neon license files cover those dependencies, not the whole Android adaptation.
Do not describe its runtime as freely licensed for copying on that basis.

This change incorporates independently checked **address/layout observations**
and DLL-selection information, attributed in `scripts/modern-layout.json`.
The generation driver and staging/variant configuration are written here using
our existing translator. No Android runtime implementation, generated game
source, Java/JNI launcher, SDL2 replacement or control layer was copied into
project sources. The reference's pre-generated sources were read only to compare
embedded PE bytes and explain required translator/runtime work.

## Binary compatibility actually checked

All Windows files were inspected as data. No installer, game executable or
Windows DLL was executed. Original archives and extracted input trees remain
unchanged. The local patch documentation identifies v1.6.1, dated 2016-10-28.

| Translation input | Bytes | SHA-256 |
| --- | ---: | --- |
| Repository original `nfs3.exe` (comparison only) | 1,589,248 | `b390be67925b2ad0857fc67dd6431ce68be597253eaa47c30789dc885a19d51b` |
| Modern `nfs3.exe` | 1,698,304 | `240a083a78ac3b836f0bdf3fe643a1c6568c12eefa5a186a2f6edd808596dca6` |
| Original `eacsnd.dll` | 42,496 | `30288653eb2e0b59a3173530433a4adb8ea0dc66cdbc46aadf742dc53ab62b46` |
| Original `softtria.dll` | 304,482 | `8ea15aac0a7095b7d750cd75bbc9095553b6f708d1b89ca807864294a1a12b02` |
| Original `voodoo2a.dll` | 93,382 | `f65f00e6fa6a5a67e11ff38d661b3d493474d0e075c9183a7b244b1143cea88e` |

The three original DLLs also match the user's original CD extraction. Patch
DLLs differ and are rejected as translator inputs. For example, patch
`drivers/glide3x/voodoo2a.dll` is 69,120 bytes, SHA-256
`f15f4f574ddd94b057c7b6e43c17c290d12baf9f362d34004c488487033c689b`.

Both executable images have base `0x400000` and entry `0x4f7fa0`. These Watcom
images have zero `Misc_VirtualSize`; the existing loader uses their raw extents,
including the uninitialized section extent with no file payload.

| Region | Original address / extent | Modern address / extent |
| --- | --- | --- |
| Code (`AUTO` / `.code`) | `0x401000 / 0x133000` | same |
| `.idata` | `0x534000 / 0x1600` | same |
| Data (`DGROUP` / `.data`) | `0x536000 / 0x37600` | same |
| `.bss` | `0x56e000 / 0x4aa400` | `0x56e000 / 0x4b1000` |
| `.reloc` (discarded after applying relocations) | `0xa19000 / 0x17800` | `0xa1f000 / 0x17200` |
| `.rsrc` | `0xa31000 / 0x800` | `0xa37000 / 0x1b800` |

PE SizeOfImage changes from `0x632000` to `0x653000`. More directly, the retained
executable sections end at `0xa31800` and `0xa52800`. This proves the reference's
**`0x21000` DLL hint shift** for the accepted inputs. The actual rebased DLL image
bases are `0xa52800`, `0xa5fc00`, `0xaa3200`; their first code sections begin
`0x1000` later. The driver derives and verifies the shift rather than applying
it to arbitrary binaries.

Comparison against the reference's generated sources found byte-identical code,
data and resource sections for the Modern executable. Its IAT also matches
after the translator's synthetic import-address replacement: **207 import
slots**. After generating locally, **all 17 embedded executable/DLL section
arrays** match the reference byte for byte, including relocated DLL contents
and normalized import sections. This is strong compatibility evidence for the
script inputs, not a claim that an unpublished reference PE file hash was checked.
The fork does not supply a whole-input-executable hash to compare directly.

The local driver rejects any size/hash mismatch before applying address hints.
Only fingerprints, addresses and preparation code belong in Git; generated C++
embeds original bytes and therefore stays under ignored `build/`.

## Translator corrections and remaining instruction work

The Modern executable reuses original addresses but changes code/data boundaries.
The pinned layout retains the previously verified code replacements, data
extensions, callbacks and DLL shift. No reference runtime implementation was
copied. This continuation leaves checkpoint `65c8bc2` untouched and all subsequent
work uncommitted; no additional commit or push was made.

Mixed indirect jump tables now always enter a generated switch. Local targets
stay local; explicit external cases tail-dispatch only to registered instruction
entries, preserving the guest stack. The default remains fatal. The generator
rejects a target in the middle of a local instruction or an unregistered external
target. Both executable and DLL writers use this rule. No target was removed.

| Verified PE instruction | Bounds and actual table contents | External entries |
| --- | --- | --- |
| `0x441d0a: jmp [edx*4+0x441c90]` | `cmp edx,5; ja` bounds six slots: `441d11,441d11,4421e0,4422d0,442114,437820` | `0x437820`, a registered entry starting with a load from `0x555c28`. |
| `0x44928e: jmp [edx*4+0x449218]` | `cmp edx,6; ja` bounds seven slots: `449295,4492aa,4492bf,4492d4,449371,4492e9,449383` | `0x449371` and `0x449383`, registered entries beginning with calls to `0x448f50` and `0x4491b0`. |

`tests/test_indirect_jumps.py` compiles and executes a small generated C++ switch:
two local cases, external cases including the exclusive function end, unchanged
guest ESP, a fatal unknown target, and rejection of invalid instruction entries.
All four tests pass. This is a dispatcher fixture, not execution of game menus.

The following instruction groups now have generation support and executable
semantic fixtures in `tests/test_modern_instructions.py`:

- LOOP-family branch tracking and decrement without changing flags; LODS byte,
  word and dword; CMPS word/dword and existing REP(E/NE) wrappers with operand
  strides and direction flag preserved.
- SETAE, SETL, SETLE and their related aliases; BT/BTS/BTR/BTC, including signed
  memory bit indices that address preceding words and carry extraction.
- XADD with arithmetic flags. LOCK XADD uses one sequentially consistent atomic
  fetch-add, with an alignment assertion; the prefix is never discarded. The
  fixture checks two concurrent threads and register/address aliasing.
- Integer x87 FIADD/FIMUL/FIDIV/FISUBR and non-popping FIST, using existing guest
  rounding control. FIST checks overflow/NaN before host conversion, returns
  integer indefinite for masked invalid conversion, and remains fatal for an
  unsupported unmasked invalid exception. Existing MMX/FPU configuration and
  simulation timing are unchanged.

Two false instruction reports were resolved as **data**, only for the pinned
Modern PE: `0x47bbb8..0x47bc20` contains a string/padding and the 23-slot table at
`0x47bbc0`, used by `0x47bc28` after a `0x16` bound check. Its pointer low bytes
were decoded as DAS. `0x4ca480..0x4ca4b0` contains floats/vectors referenced by
`fmul [eax*4+0x4ca480]` at `0x4cbdd7` and vector pointers at `0x4cab6e` and
`0x4cac35`; its bytes were decoded as AAS. The bytes remain embedded in the image.
In contrast, the CMPSD sequence in `0x4264c0..0x4264eb` is real partial-copy code
and was translated, not discarded as data.

Generation still exits **2 / incomplete** for 60 distinct real CRT instructions:

| Pending instruction | Distinct addresses | Evidence / remaining uncertainty |
| --- | ---: | --- |
| LES | 18 | Executable formatting code includes `0x4fe276`, `0x4fe2ce`, `0x4fe357`; branches inspect format flags, including far-pointer `%n` handling. Analogous paths occur in the three original DLLs. Nonzero selector semantics are not implemented. Execution of these conditional paths is unproven. |
| FNSAVE / FRSTOR | 5 / 5 | Executable entries `0x4ff590` (instruction `0x4ff591`), `0x4ff598`, and `0x4ff624` (`0x4ff62c/0x4ff650`) save/restore CRT x87 state. `0x4ff59c` conditionally installs callback pointers at `0x56acf0/0x56acf4`. The current FPU does not model a complete architectural environment/tag word; a faithful implementation needs separate work. |
| INT 6 | 32 | Watcom floating-emulation/exception paths, beginning at `0x526afe` in the executable and `0xaa8292` in the relocated software driver. Dynamic execution is unproven. They must not become successful no-ops. |

Unknown instructions now abort with their guest address and decoded instruction
via `x86::unsupportedInstruction`, and remain listed as unsupported in generation
metadata. A test confirms a real LES encoding terminates and prints its address.
`scripts/audit-modern-translation.py` inventories unique sites, checks their bytes
against the accepted PE/DLL inputs and records table/data evidence. Registration,
static presence and dynamic reachability are deliberately separate facts.

The three earlier generic invalid/end-of-stream notices are verified exact ends
of DLL code sections (`0xa5ac00`, `0xa9cc00`, `0xab0e00`). The decoder now labels
an exact section end separately; a decode stopping inside the section remains
an invalid/truncated diagnostic. No invalid instruction is converted to NOP.

## Windows imports added in small groups

All 14 new imports now bind and compile. Arguments are 32-bit guest stdcall slots;
the existing Wrapper writes EAX and pops the return slot plus four bytes per
argument. Packed pointer arguments retain guest addresses, including integer
resource identifiers. Host pointers are never returned to guest code.

| Group / APIs | Consumers verified in the local PE | Implemented behavior and limits |
| --- | --- | --- |
| GetProcessHeap (0 args), HeapAlloc (3), HeapFree (3), HeapReAlloc (4), HeapSize (3) | Initialization `0x4a3df2` stores the heap at `0x9f3d40`; wrappers `0x4f1ef4..0x4f1f57` request flags 0 or 8 and preserve ECX/EDX. | Per-application owned allocation table and serialized operations over MemMap. Checked exhaustion, requested sizes, zeroing only new bytes, valid zero-sized allocations, preserve old blocks on failed realloc, in-place-only failure, invalid-handle/pointer failure. Unsupported flags fail diagnostically; allocation SEH on exhaustion remains explicitly fatal. Page-granular allocations can use more guest space than a native Windows heap. |
| timeGetTime (0), PlaySoundA (3) | Sixteen direct timer sites, including `0x48eb97`, `0x49faba`, `0x4ed169`, `0x4f2792`. Sound wrapper `0x4f1fb0` loads a resource, then passes flags 7 at `0x4f1fc0`. | timeGetTime reuses the monotonic SDL clock with DWORD wrapping. PlaySoundA's non-null sound requests return FALSE and log the first eight failures; embedded UI WAVE playback is **not implemented**. A null stop succeeds because no PlaySound-owned streams exist. Existing game/DirectSound audio was not replaced. |
| FindResourceA (3), LoadResource (2), LockResource (1), SizeofResource (2) | `0x4f1f58..0x4f1fac` request type 10 by name and consume guest data addresses and lengths. | Generator configures the real executable resource section. Bounds-checked type/name/language traversal, numeric IDs, ASCII names with case folding, neutral/en-US/first available language fallback; resident guest pointers. Main module handles 0, 1 and image base accepted; arbitrary DLL modules/Unicode name lookup are not implemented. Invalid structures fail with a diagnostic and thread-local GetLastError/SetLastError. |
| GetPrivateProfileIntA (4), GetPrivateProfileStringA (6), GetPrivateProfileSectionA (4) | `0x4b5908/4b594a/4b598c/4b59af/4b59d2/4b59fc` and shared wrappers `0x4fb6f0..0x4fb72b`. | Read through existing mapped/case-insensitive File paths. ASCII sections/keys, defaults, quoted values, decimal/hex/signed integers, string truncation, key/section lists and double-NUL section lists. Missing files/keys use caller defaults. No Windows registry INI redirection, Windows-directory search, UTF-16 profile support or persistence. Oversized/UTF-16 input is diagnosed; local Modern profiles are ASCII. |

Focused WASM/Node tests pass for heap exhaustion and failed realloc preservation,
stdcall stack cleanup, monotonic clock, the explicit unsupported sound result,
resource bounds/errors, INI case/path handling and truncation. They also load the
**actual pinned Modern PE** as read-only test data and verify ABOUT.QFS (47,372
bytes), SNAP.WAV (3,240 bytes, RIFF header) and icon 100 (1,128 bytes). These are
API tests, not browser/menu validation. The MemMap search was corrected to avoid
unsigned underflow/out-of-bounds writes on exhaustion and to permit the final
available block; its existing fatal allocation constructor remains fatal.

The API contracts were checked against Microsoft's documentation for
[HeapSize](https://learn.microsoft.com/en-us/windows/win32/api/heapapi/nf-heapapi-heapsize),
[GetPrivateProfileSectionA](https://learn.microsoft.com/en-us/windows/win32/api/winbase/nf-winbase-getprivateprofilesectiona)
and [PlaySound](https://learn.microsoft.com/en-us/previous-versions/dd743680(v=vs.85)).
The supported browser subset and failures are stated above rather than claiming
full Windows compatibility.

Per-group evidence is in ignored `local/modern-unblock-718_1w8e/`: generation and
compilation logs for jumps, instructions, heap, clock/audio, resources, profiles
and final link, plus API consumer disassembly and the verified instruction audit.
Heap/clock regenerations were byte-identical to the preceding generated sources,
so their build reused those verified files instead of recompiling an identical
source tree under another path. Subsequent generator changes use new trees.

## Isolated variants and reproducible preparation

Use Python 3.11+ for preparation and the approved local Python 3.13 virtual
environment with **Capstone 5.0.7** for generation. The initial host Python 3.15
venv failed to bootstrap pip; `local/modern-tools-py313` succeeded using the
already installed SDK Python. Only the explicitly authorized local Capstone
installation was performed; system Python and SDK installation were not changed.

The existing extracted patch directory is
`local/resource-audit-egqtxajs/patch-files`. The input archive was listed and
extracted in the earlier resource audit; this stage does not extract it again.

```sh
# Each output must be NEW; both scripts refuse to overwrite existing outputs.
local/modern-tools-py313/bin/python disassemble_nfs3hp_modern.py \
  --patch-directory local/resource-audit-egqtxajs/patch-files \
  --dll-directory nfs3hp --output build/disassembly_modern

local/modern-tools-py313/bin/python scripts/prepare-modern-web-data.py \
  --original-directory local/web-data-paths \
  --patch-directory local/resource-audit-egqtxajs/patch-files \
  --dll-directory nfs3hp --output local/web-data-modern

# Normal builds still refuse publication while unsupported instructions remain.
NFS_WEB_VARIANT=modern NFS_WEB_MODE=perf bash scripts/build-web.sh

# Original remains the default. Rebuilding receives a new, unvalidated ID.
NFS_WEB_VARIANT=original NFS_WEB_MODE=perf bash scripts/build-web.sh
```

These output directories already exist in this workspace. For another generation
or preparation, choose new ignored output directories; set
`NFS_MODERN_DISASSEMBLY_DIR` to the new translation and pass the new data directory
as the build script's first argument. Generation exit 2 means incomplete, not a
validated translation; do not discard its diagnostics and call it successful.

| Item | Original | Modern |
| --- | --- | --- |
| CMake selection | `NFS3_VARIANT=original` | `NFS3_VARIANT=modern` |
| Generated source | Existing `src/nfs3hp/disassembly` | Ignored `build/disassembly_modern` or explicit new path |
| Resource staging | `local/web-data-paths` | `local/web-data-modern` or explicit new layer |
| Performance build | `build/web-perf` | `build/web-modern-perf` |
| Debug build | `build/web-debug` | `build/web-modern-debug` |

The modern layer copies the original staging into a new directory, then applies
**61 patch files** (60 replacements, one new path), plus derived configuration
and original DLL data inputs. It has 972 manifested files. The base asset hashes,
all patch-source hashes, replacement provenance, input PEs and generated settings
are recorded in `modern-layer.json` / `asset-manifest.json`. The existing 27-slot
install.win is preserved. No resource is overwritten in either input tree.

The derived INI selects `webglide2`, leaves 16-bit menus and huge-texture defaults
unchanged and disables the unimplemented Windows screenshot feature. The layer
contains original `eacsnd.dll`, `softtria.dll` and `voodoo2a.dll` as data; the
translated implementations will run, not those Windows files. Patch Glide 3,
nGlide and dgVoodoo DLLs are absent. Runtime driver-path lookup still needs work;
writing this INI does not prove the driver can yet load.

The build script verifies generation source hashes and agreement between the
staged executable and translation fingerprints. CMake rejects crossed original/
modern staging. The metadata writer refuses to publish a runnable modern manifest
while generation is incomplete, unless the explicit startup-only preview option
is used. That option preserves the incomplete status and unsupported inventory;
it does not mark a translation complete. All builds retain the existing worker isolation
and build-coherence mechanisms; generated JS/WASM are not manually edited.

## Rendering improvements and limits

The intended route is the recompiled **original Voodoo2 THRASH driver → Glide 2
runtime → WebGL2**, as in the functional baseline. Modern's executable-side
fixes, updated menu/HUD/text resources and INI settings are candidates to become
available after translator/runtime work; none has been validated in this web
variant yet. In particular:

- The patch's native Glide 3 driver is not a drop-in replacement for Glide 2.
  Widescreen Hor+ FOV behavior and driver-specific improvements need separate
  work; stretching a canvas is not equivalent to correcting FOV.
- Full HD, arbitrary modes, huge textures, 32-bit menus, screenshots, fog and
  mirror/wheel/model improvements must be assessed against the active driver.
  Packaging patch resources does not establish those features work.
- Windows nGlide/dgVoodoo, Alt+Tab and process-affinity fixes do not automatically
  translate into browser features. This stage does not add unrelated optimization.
- The original sound DLL is retained, so improvements specific to the patch's
  replacement sound DLL are not included merely by recompiling the executable.
- This archive is Modern Patch and its supporting resources, **not a separate
  high-resolution texture pack**. No additional texture pack was obtained.
- Saves remain MEMFS-only; persistence and multiplayer are not implemented here.

## Previous results and first real Modern startup failure

| Stage | Actual result |
| --- | --- |
| Pinned inputs / resource isolation | Input fingerprints and derived layer retained. Original resource staging and served artifact hashes are unchanged. |
| Generation | 102 files generated in `build/modern-final/disassembly_modern`; exit 2, incomplete for the four CRT categories above. No mixed-table errors remain. |
| Modern compilation | All translation/runtime units compile with `-Wall -Wextra -Werror`, Release `-O3 -g2`, assertions, SDL3, pthreads, SIMD and WebGL2. |
| Modern linkage | **Succeeded**. HTML/JS/WASM/data and symbol map produced in `build/web-modern-perf`. This does not resolve pending instructions. |
| Modern runtime/resources | Node runtime, pthread pool, 972 manifested assets (478,688,189 bytes), writable MEMFS and launcher mismatch guards pass. Game main is not called by these checks. |
| Modern Safari 26.2 startup | Native WebDriver Start click executes real game main. Build/page/WASM identity and crossOriginIsolated=true confirmed. SDL initializes; Modern's required-files check displays a fatal message and calls ExitProcess(0). No window/context, menu or race validated. |
| Original regression | Separate `build/web-original-check` compiles/links; Node runtime, 965 original assets, launcher guards and shared API probes pass. This is not another manual race validation. |

A second translator regression regenerates the original into the new ignored
`build/original-regenerated-check/src/nfs3hp/disassembly` tree, leaving the
checked-in generated sources untouched. All **94 regenerated units compile**
with the original check's captured compiler flags and link with its shared entry
and runtime objects. The resulting WASM passes the Node runtime/965-asset check.
Its runtime ID is inherited from those original-check objects; it is a generator
regression artifact, not another separately published/manual-validated build.
Legacy unsupported-site diagnostics remain in the original regeneration too;
this does not establish those paths execute. Local reproduction helpers and
logs are in the audit directory (`regenerate-original.py`,
`compile-regenerated-original.py`, `original-regenerated-build.log`).

Final Modern diagnostic build: **nfs3-modern-probe-20261025T022150Z**.
Original regression: **nfs3-original-check-20261025T022016Z**.
The served functional original remains **nfs3-perf-20261024T215044Z** at the root.

Safari evidence is saved under ignored `local/web-build-logs/`, with the Modern
build ID and `-batched-safari` suffix (log, state and screenshot). The earlier
preview `nfs3-modern-probe-20261025T022016Z` reproduced the same fatal message.
Its symbol map resolves the stack to `Application::sub_4a3db0` →
`Application::sub_4b570a` → worker-safe MessageBoxA. The full message says the
required files are absent/corrupt and asks for FEDATA/GAMEDATA plus Modern Patch.
This is the game's generic diagnostic; it does **not** establish corrupt assets.

The pinned PE proves the relevant check: `0x4a3e6b` calls `0x4a3984`, and a zero
result leads to the message at `0x4a3e74..0x4a3e79`. The checker walks runtime
path pointers in tables `0x4a3938` and `0x4a3970`; `0x4f916c` calls the
GetFileAttributesA wrapper at `0x4f915e` and requires FILE_ATTRIBUTE_DIRECTORY
(bit `0x10`). Our existing GetFileAttributesA opens a File and returns **0x1**
for every successful open, or -1 for failure. Thus that directory predicate
cannot succeed even for a real existing directory. This is a demonstrated runtime
compatibility blocker, independent of the four pending CRT instruction classes;
no unsupported-instruction trap occurred in this startup observation. Exact
runtime path strings should be captured when correcting the attribute API.

The next small change is to add a mapped `stat`-based file-attribute query through
the existing File path resolver, distinguishing directories, files and absence,
then test it and repeat **this exact Modern startup check** in Safari. Do not
bypass the game's resource check or return directory success for every path.
The later optional-directory creation checks and driver-basename resolution
remain separate follow-up risks. No claim is made about Modern menus, graphics,
UI sounds, improvements or races working yet.

## Repeating the diagnostic preview without replacing original

Normal metadata publication still rejects incomplete Modern translations. To
repeat this explicitly incomplete startup preview after reviewing its inventory:

```sh
source "/Volumes/WD Black SN770 2TB/Development/emsdk/emsdk_env.sh"
export EM_CACHE="$PWD/local/emscripten-cache"
export EM_PORTS="$PWD/local/emscripten-ports"

# The generation output already exists; choose a NEW path to regenerate it.
emcmake cmake -S . -B build/web-modern-perf -G Ninja \
  -DCMAKE_BUILD_TYPE=Release -DNFS3_VARIANT=modern \
  -DNFS_WEB_FLAVOR=modern-probe -DNFS_WEB_PERFORMANCE=ON \
  -DNFS_WEB_API_TESTS=ON -DNFS_WEB_DIAGNOSTIC_TESTS=OFF \
  -DCMAKE_EXPORT_COMPILE_COMMANDS=ON -DWITH_PEDANTIC_FPU=OFF \
  -DNFS3_MODERN_DISASSEMBLY_DIR="$PWD/build/modern-final/disassembly_modern" \
  -DNFS3_WEB_DATA_DIR="$PWD/local/web-data-modern"
cmake --build build/web-modern-perf --target nfs3hp web_modern_api_test -j4
python3 scripts/write-web-build-info.py build/web-modern-perf \
  --allow-incomplete-modern-preview
node scripts/run-web-probe.cjs "$PWD/build/web-modern-perf/web_modern_api_test.js"

# Restart only a verified previous project server, keeping the fixed port 8001.
python3 scripts/serve-web.py --directory build/web-perf \
  --preview-directory build/web-modern-perf
```

The explicit preview flag retains `generationStatus=incomplete`, the four
unsupported categories and a startup-only label in build metadata. The page
shows and logs the warning. The server verifies every artifact hash, refuses an
incomplete preview as its root build, and gives each route its own build header.

- **Original:** http://127.0.0.1:8001/nfs3hp.html — remains the functional baseline.
- **Modern diagnostic:** http://127.0.0.1:8001/modern-preview/nfs3hp.html — confirm
  the Modern ID and incomplete warning, click Start, then Download log. The
  current expected result is the required-files diagnostic, not a working menu.
- To return to original, open the root URL. To disable the preview route entirely,
  restart the verified project server with only `--directory build/web-perf`.

The existing Safari probe accepts `--page-path /modern-preview/nfs3hp.html`
with `--directory build/web-modern-perf`. It captures logs/state/screenshot and
reports this startup as failed. It does not validate a menu by merely loading the
runtime, and never completes races. Only the user validates complete races.
