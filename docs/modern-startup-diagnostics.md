# Modern web startup: file attributes and subsequent runtime blockers

Historical investigation record. Modern is now the only active target, served
at the main URL. Use [the active Modern guide](modern-active-development.md)
for current commands and limitations; original-serving and preview instructions
below describe the earlier stages.

Later race-loop investigation and partial-race results are documented in
[Modern race-loop stack diagnostics](modern-race-stack-diagnostics.md). Statements
below about races not being started describe this earlier startup investigation.

This continuation preserves checkpoint `65c8bc2f86c0132a1b334e936de95cc4217717ce`
and all subsequent uncommitted integration work. No commits or pushes were made.
The original remains at http://127.0.0.1:8001/nfs3hp.html and the explicit Modern
preview remains at http://127.0.0.1:8001/modern-preview/nfs3hp.html.

## File attributes: corrected and exercised by the real game

GetFileAttributesA previously opened a File and returned 1 for every successful
open. Modern's `0x4a3984` resource check requires bit 0x10 for directories through
`0x4f916c`, so valid resource directories were rejected.

The implementation now calls File::getAttributes, through the existing game-root,
drive, slash and case-insensitive path resolution. File construction shares the
same resolver. POSIX/MEMFS uses stat; native Windows delegates to its attribute
API after resolving the path. Directories return FILE_ATTRIBUTE_DIRECTORY (0x10),
ordinary writable files FILE_ATTRIBUTE_NORMAL (0x80), and files without any write
mode bits FILE_ATTRIBUTE_READONLY (1). This is the filesystem's available subset;
NTFS hidden/archive/compression metadata and reparse-point semantics are not
invented for MEMFS. No file contents are read to determine attributes.

Failure returns INVALID_FILE_ATTRIBUTES (0xffffffff), with thread-local
GetLastError: missing leaf 2, missing/non-directory parent 3, denied access 5,
null parameter 87, excessive path length 206, otherwise general failure 31.
Empty paths return 3. Successful queries preserve the previous last error.
The first 32 calls are logged with guest path, result and error; there is no
per-frame log. Missing paths are never turned into directories.

WebAssembly/Node probes cover file/directory/missing leaf/missing parent,
non-directory parent, readonly mode, null input, mixed case, Windows drive paths
and trailing slash. The real Safari run of
`nfs3-modern-probe-20261025T023722Z` logs successful queries for speech, movies,
tracks, cars, render, HUD, audio and FEDATA directories; movie files return 0x80.
The prior required-files message disappears without bypassing the game check.

The original executable's direct consumers were inspected against its local PE:
`0x4f02ef` and `0x4f03f9` reject missing paths and directory bit 0x10, while
`0x4f05f5` checks readonly bit 1 before writing. Its softtria/voodoo2a CRTs have
analogous readonly consumers. Import thunks are reported separately from those
call sites; eacsnd does not import the API. Evidence is in
`local/modern-startup-6gj1dh9s/attributes-consumers.json`.

The behavior was checked against Microsoft's
[GetFileAttributesA contract](https://learn.microsoft.com/en-us/windows/win32/api/fileapi/nf-fileapi-getfileattributesa)
and [attribute constants](https://learn.microsoft.com/en-us/windows/win32/fileio/file-attribute-constants).

## Follow-up blockers demonstrated in Safari

Each row was reached by native WebDriver Start clicks into actual game main,
using new identifiable builds, not by assigning guest state or clicking a fake
menu. Logs, state and screenshots are under ignored `local/web-build-logs/`.

| Build | Observed blocker | Change and evidence |
| --- | --- | --- |
| `nfs3-modern-probe-20261025T023722Z` | GetDesktopWindow assertion (`user32.cpp`). | PE `0x4b579a..0x4b57b0` requests desktop → DC → BITSPIXEL and requires at least 8. Added per-application virtual desktop/DC handles. GetDeviceCaps reads SDL's desktop display mode for BITSPIXEL; unsupported indices and invalid handles return diagnostic failures. |
| `nfs3-modern-probe-20261025T023943Z` | GetModuleHandleA assertion. | SDL reports ABGR8888/32 bits and the display check passes. The subsequent PE wrapper `0x4f1ed4` looks up KERNEL32.DLL / SetDllDirectoryA, guarded by null-result branches. Missing module/exports now return NULL with errors 126/127 instead of asserting or returning -1 as a successful-looking handle. |
| `nfs3-modern-probe-20261025T024432Z` | "Cannot load the thrash driver." | Exact requested path: `C:\drivers\webglide2\voodoo2a.dll`. Added explicit per-application bindings for prepared original DLL paths; no arbitrary path-to-basename fallback. Metadata publication verifies the three staged DLL SHA-256 hashes against the translation inputs before serving. |
| `nfs3-modern-probe-20261025T024704Z` | SetWindowPos assertion after graphics initialization. | Real SDL window/context creation and WebGL commit succeed. PE `0x4cdb64` calls SetWindowPos with flags 0x14 (NOACTIVATE / NOZORDER) for desktop centering; its return value is ignored. Unsupported native positioning now returns FALSE / ERROR_NOT_SUPPORTED (50), with full bounded diagnostics. No successful move or resize is claimed. |

The virtual desktop describes SDL's browser display, not access to the macOS
window manager or GDI drawing. SDL Emscripten itself publishes a virtual 32-bpp
mode; this does not prove arbitrary graphics formats or desktop capabilities.
Only BITSPIXEL is implemented; other GetDeviceCaps indices return 0 and error 50.
The implementation follows the meaning documented for
[BITSPIXEL](https://learn.microsoft.com/en-us/windows/win32/api/wingdi/nf-wingdi-getdevicecaps)
and obtains the format through
[SDL_GetDesktopDisplayMode](https://wiki.libsdl.org/SDL3/SDL_GetDesktopDisplayMode).

Named module lookup checks loaded LibraryHandle resources. Existing bare library
names remain supported. Named dynamic system modules such as KERNEL32.DLL are not
exposed by the current module registry; Windows-only optional dynamic APIs remain
unavailable, despite directly imported emulated kernel32 functions being usable.
GetProcAddress validates handles and preserves guest string/ordinal arguments;
missing exports and unsupported ordinal lookups fail explicitly. Tests cover
missing modules/exports, loaded-module lookup, real registered DirectDrawCreate,
release, and rejection of an unbound path.

Modern's three explicit path bindings are:

- `eacsnd.dll` → translated original eacsnd.dll.
- `drivers/webglide2/voodoo2a.dll` → translated original Glide 2 driver.
- `drivers/softtri/softtria.dll` → translated original software driver.

Only Modern main installs these bindings. They use the same filesystem resolver
and require existing non-directory inputs. Publication checks actual bytes
against pinned hashes in modern-layout.json; no patch Glide 3 DLL is accepted.
The existing renderer/context reuse, timers, text input, performance collection,
SDL3, guest simulation timing and original staging are preserved.

## Limits retained

The visible preview warning and downloadable log still identify **60 unsupported
CRT instruction sites**: LES, FNSAVE, FRSTOR and INT. They remain fatal with an
address and decoded instruction, and generation remains incomplete. No unknown
instruction is translated as NOP.

PlaySoundA still returns FALSE for sound requests and does not play its embedded
UI WAVE sample. Other music/cinematic/race audio uses the existing game/SDL audio
backend; the PlaySoundA limitation does not establish a global audio failure.
Native desktop positioning and broader GDI behavior are also unsupported.
Complete race validation belongs to the user, never this automation.


## Final point reached and validation scope

**Modern build: nfs3-modern-probe-20261025T024949Z.** Compilation and linkage
succeeded with the existing Release optimization and diagnostics; generation
still describes an incomplete translation. The server's root remains original
`nfs3-perf-20261024T215044Z`, with unchanged artifact hashes. Both routes use 8001
and retain separate build metadata, WASM/data and resource staging.

Safari 26.2's real game run presents the cinematic, then reaches **Game Setup**
after a native Escape key. Native Enter opens One Player, native Down/Up changes
the race-type selection, and Enter opens Single Race name editing. Backspace
erases Player1; native keyboard input enters **JMG**, and Enter confirms it.
The resulting **Main Menu / One Player Single Race** visibly shows
**Player 1 Name: JMG**, Chevrolet Corvette (B), and Hometown (2 Laps). The
car/course text is observed menu state, **not** a validated race configuration.
RACE was never pressed, and no race was started, driven or completed.

A focus limitation of automation was isolated without changing the game's text
code. Initially document.hidden was false but document.hasFocus was false;
trusted keydown/keypress events reached the canvas while SDL keyboard focus was
null, so no SDL_TEXT_INPUT / WM_CHAR was generated. Re-selecting the WebDriver
window restored document focus and SDL focus; the existing ten-second bounded
probe then recorded SDL 0x303 → Win32 0x102 for the entered characters. Uppercase
JMG was subsequently typed and confirmed through keyboard events, never assigned
to guest memory, a name variable or DOM text. The startup probe now also records
and reacquires document focus, independently of page visibility.

Native WebDriver Actions and Element Send Keys were used; the successful final
sequence used keydown/keyup Actions with the window focused. Text diagnostics
were enabled only around name editing. A temporary canvas-only event observer
was bounded and removed. Screenshots and logs are under
`local/modern-startup-6gj1dh9s/interactive-*`, especially
`interactive-name-empty`, `interactive-name-uppercase-jmg`,
`interactive-name-confirmed` and `interactive-final-menu`.
The owned automation session was closed after evidence capture.

Performance phase labels are manual. Earlier samples remain labeled intro even
when the screenshot proves a menu; no phase was inferred from that label. A
manual **menu** marker and explicit observation were added to the final log only.
The launcher may still say "Starting the game" because it cannot infer the
internal game screen. The menu claim comes from the rendered game and native
interactions. AudioContext running and audio-feed counters are observed; audible
quality and simulation speed require the user's race test.

| Check | Final result |
| --- | --- |
| File attributes and shared API WASM/Node probes | PASS for Modern and original, including invalid/missing inputs and module/export/path-binding tests. |
| Modern compile / link | PASS; original DLL path associations active and fingerprint-checked. |
| Original regression compile / link | PASS in separate build, ID `nfs3-original-check-20261025T025707Z`; served original not replaced. |
| Node runtime / staged assets | PASS: original 965 assets; Modern 972 assets; writable MEMFS. These checks do not invoke game main. |
| Launcher build-coherence / diagnostics checks | PASS for both variants: mismatched server/WASM rejected, known warning aggregation retains counts and real errors. |
| Safari graphics / startup | PASS for this observed introduction and menu path, without a fatal engine error. |
| Safari native navigation / text | PASS for the stated sequence through confirmed JMG. |
| Modern race, driving controls, results, audio quality | Not tested by automation; manual validation required. |

There is no further demonstrated fatal blocker on the observed menu path.
Unsupported CRT paths, PlaySoundA, desktop positioning and broader API behavior
remain limitations; reaching a menu does not validate them. Original shared code
was rebuilt and checked; the user's previous original race validation is not
extended to Modern or to all cars/courses/modes.

## Next manual test

1. Open http://127.0.0.1:8001/modern-preview/nfs3hp.html in Safari 26.2 and confirm
   `nfs3-modern-probe-20261025T024949Z` plus the incomplete-translation warning.
2. Click Start, keep the Safari window and game focused, and press Escape to skip
   the introduction. Choose One Player → Single Race.
3. Erase the name, type JMG and confirm. Record the actual car/course/settings.
4. The user may now start and complete a race, checking driving, simulation speed,
   presentation, audible music/effects and results. Use Mark phase → menu/race
   when appropriate; these are manual diagnostic markers.
5. Download log before reloading if anything fails. Saves remain MEMFS-only.
   Open the root original URL to return to the preserved baseline.

Audit and per-step logs remain ignored under `local/modern-startup-6gj1dh9s/`.
No Modern source, DLL or resource from the Android fork was copied. No tools were
installed, no archives or source resources were modified, and no additional
features, multiplayer or Glide 3 were added.
