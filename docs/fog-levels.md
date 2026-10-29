# Original fog verification and web density levels

This is the historical four-level launcher record. The active
[five-level in-game implementation](in-game-fog-menu.md) removes that selector,
retains the same named stored preference and replaces Medium/High powers with
the explicitly requested 2/3, adding Extreme power 5. Original remains unchanged.
The formulas, launcher behavior and candidate tests below describe the older build.

**Subsequent manual result:** the user confirms a visible Original → Medium →
High increase in Safari with this candidate. Their log records applied levels
and completed Medium/High IndexedDB writes, but does not establish restoration
after reload. No complete race or additional audible validation is claimed.
The next [object/texture diagnosis](object-texture-diagnostics.md) preserves the
levels, default and native tables; it does not strengthen fog or draw distances.

## Closed numerical verification of the supplied sample

Reference: **nfs3-modern-fog-verification-20261028T022245Z**. The user reports
subtle fog in Safari with settings High, more visible in fullscreen. The supplied
`nfs3-modern-fog-verification-20261028T022245Z-browser-log.txt` has SHA-256
`3f5ee2a46719b90084a8a76b29d6ad7186461e4605d06bf8c9a04bf62dd832d6`.
It is local evidence, not a repository asset or a source of task instructions.

The independent ordered-node search in `scripts/analyze-fog-log.py` verified both
complete 64-byte tables and their FNV identifiers. It does not reuse the shader's
exponent/mantissa expression. All **18 samples** verify: six native mode-2 samples
and twelve mode-0 samples. The latter are exactly zero. No missing-table sample
was accepted as reconstructed data.

| Table identifier | Independent factors in the active samples |
| --- | --- |
| `24793d71` | 0.441978572, 0.458245693, 0.458161420 |
| `59ec06b8` | 0.765716055, 0.755979534, 0.712068606 |

Maximum absolute error is **9.833e-8** against factorCPU and **8.754e-8** against
factorUniformCPU. Numerical interpretation of these captured states is closed:
no scale/interpolation defect is demonstrated and no correction is needed before
adding levels. These remain CPU and submitted-uniform predictions, **not GPU
readback**, a complete-race result or proof of exact visual fidelity to hardware.
The [contract, color, W scale and Hometown resource analysis](fog-interpretation.md)
remains applicable. No repeat reference capture/race is required.

## Four levels and their mathematics

The launcher labels are **Off**, **Original**, **Medium**, **High**. Medium/High
are **web enhancements**, not original Modern Patch settings. Let f be the raw
original opacity after interpolating the current original table in reciprocal W.

| Level | Optical-depth multiplier k | Applied opacity |
| --- | --- | --- |
| Off | 0 | 0 |
| Original | 1 | f, exact identity branch |
| Medium | 1.5 | `1-(1-f)^1.5` |
| High | 2 | `1-(1-f)^2` |

Optical depth is `tau=-log(1-f)`. Multiplying tau by k gives
`1-exp(-k*tau)`, hence the chosen transform. Factors 1.5 and 2 are explicit,
moderate density increases with no new color or drawing-distance parameter.
For example f=0.441978572 becomes approximately 0.583153352 / 0.688612086;
f=0.765716055 becomes 0.886599808 / 0.945111033 at Medium/High.

The shared C++/GLSL expression uses algebraically equivalent stable forms:
`increment=f*(1-f)`, Medium `f+increment/(1+sqrt(1-f))`, High `f+increment`.
This avoids cancellation in subtracting nearly equal values near zero. Results
are bounded at 1. On [0,1] the transform is monotonic, preserving ordering within
original monotonic fog regions. Original <= Medium <= High; representative
non-saturated values increase strictly, with floating-point ties/saturation at
extremes. Invalid levels/inputs do not silently become a valid density.

**The raw table and color never change.** Transform the interpolated f for the
current batch, not the stored table entries and not a previously transformed f.
Returning to Original therefore restores its previous opacity without drift.
Each new native table/region is handled independently. Native mode 0 and missing
tables never invent fog; the existing explicit failure for a fogged draw without
a loaded table remains. RGB blend order, alpha/discard, depth, culling, texture
coordinates, physics and simulation time are unchanged.

## Interface decision and the native boolean

The pinned Fog binding at 0x556924 points at native word **0x6fd1d4** and the
shared two-element localized label list **0x5561be** (IDs 0xe5, 0xe4, terminator).
Thirty bindings share that list, including weather and unrelated graphics/HUD
booleans. Original menu resources `advgrph.mnu` / `psgraph.mnu` reference
`listname=fog`; they do not provide dedicated Original/Medium/High text choices.

All identified direct references in the verified translated executable are
inventoried by `scripts/modern_fog_evidence.py`: 0x431c21 combines the word with
capability/gates using AND; 0x4377a4/ba and 0x4377d1/e5 save/restore menu state;
0x472e16 initializes it. General menu code accesses it indirectly through the
binding; native configuration readers/writers transfer the 8432-byte block.
Values 2/3 cannot be written as density levels into that boolean. Extending its
localized list/resources and all associated semantics would be a broader change.

Use **Web fog level** in the existing launcher toolbar, including fullscreen.
The existing storage controller owns the **only port preference**; the UI and an
atomic runtime mirror derive from it. No second localStorage key, native config
serializer, resource overlay, generator patch or generated-C++ edit is used.

The game's Fog remains an **eligibility gate**, not a second density selector:

- Game Fog Off disables every web level. Original/Medium/High require it On.
- Web Off also disables fog when Game Fog is On.
- Native HUD/menu/mirror/pass exclusions remain authoritative at every level.
- The launcher reports the native gate as On/Off/unknown. It does not change that
  boolean or turn disabled passes back on. A selected High with Game Fog Off is
  explicitly reported as inactive; it is not presented as a working fog effect.

Preference edits apply to the next submitted triangle via a checked atomic
value; any in-flight batch retains its captured level. This does not alter the
thread architecture or retroactively change previously queued geometry. Native
gate changes are reported from existing bounded Modern menu/video adapters.

## Storage and migration

The existing IDBFS mount/database **/nfs3-user**, origin and compatibility key
remain unchanged. Manifest **schema 2** adds `preferences: {fogLevel: ...}` using
lowercase values `off/original/medium/high`. Native save-file payloads and their
hashes are preserved. A validated schema-1 snapshot migrates in the same database:

- Default is Original when no custom preference exists.
- A validated committed native config.dat with DWORD **0 at offset 0x1694**
  (0x6fd1d4 minus 0x6fbb40) reliably migrates to Off. Packaged/uncommitted bytes
  are not treated as a saved user preference.
- On/unknown native values migrate to Original. Explicit schema-2 preferences
  take priority over migration inference on subsequent restores.
- Full preflight validation precedes restore. Migration writes a new manifest
  through the existing serialized IDBFS transaction; native payloads stay intact.
  Invalid schemas/levels block restoration and preserve existing remote data.

Restore applies the runtime preference **before Start is enabled**, hence before
graphics state submission. Edits may affect rendering while saving, but the UI
shows Saving/Not saved until the IDBFS callback confirms the transaction. A failed
save retains a pending preference for Retry saving. Concurrent edits are serialized
by revision; completion of an older transaction never confirms a newer choice.
Temporary mode remains explicit and does not overwrite IndexedDB.

Launcher preferences do not need a native game-file write. Changing the original
in-game Fog gate still follows the game's existing confirmation/save behavior.
An older schema-1-only artifact will reject the newer manifest instead of silently
rewriting it; backwards reading by those historical builds is not implemented.
Do not clear storage or switch databases for rollback.

## Diagnostics, sources and technical validation

Candidate: **nfs3-modern-fog-levels-20261028T113513Z**, separate
`build/web-modern-fog-levels`, at **http://127.0.0.1:8001/nfs3hp.html**.
1280x720 and earlier supported modes remain. Debug and historical artifacts stay
separate. The checkpoint is still e346c6a; all subsequent changes remain uncommitted.
No browser/game/WebDriver/capture is run by the agent.

Normal `[fog level]` diagnostics report level, native mode, table identifier and
one original/applied prediction per captured batch state. Budget is two active
states and one Off state per level/renderer. Full table/state/three-vertex dumps
are disabled normally; `?fogTrace=full` explicitly enables the bounded detailed
trace if a future defect needs it. Errors/assertions remain visible.

Files added/updated for levels include:

- `include/lib/glidefog.h`, `include/lib/webfog.h`, `src/lib/webfog.cpp`,
  `include/lib/gliderenderer.h`, `src/lib/gliderenderer.cpp`: shared stable transfer,
  checked atomic preference, immutable per-batch level, uniforms and diagnostics.
- `web/fog-controls.js`, `web/shell.html`, `web/user-storage.js`, `cmake/Web.cmake`:
  English UI, restore ordering, schema migration and existing transaction reuse.
- `src/nfs3hp/web_video_modes.cpp`: read-only game Fog gate notification; no new
  native values are written. The original boolean is retained.
- Fog/launcher/storage/control/runtime tests and `scripts/analyze-fog-log.py`,
  `scripts/modern_fog_evidence.py`: independent verification and regression probes.
- This record and the current interpretation/development/manual-validation guides.

Technical checks cover exact Original identity, zero Off, 100001-point ordered
transfer sweep, independent optical-depth reference, endpoints/invalid inputs,
three different table shapes, repeated level switching without table mutation,
separate batches, native Off/no-table behavior and atomic invalid-request rejection.
C++ synthetic captures roundtrip through the independent Python verifier at all
four levels. Controlled storage tests cover v1 Off/On/unknown migration, preserved
config/save payloads, failed migration/retry, all levels after restore, invalid
schema/value rejection and a deliberately held transaction with concurrent edits.
Controlled UI/launcher checks cover restore-before-Start, saved/pending/error and
native gate messages. They do not establish Safari IndexedDB durability, native
selector focus or visual quality. GPU shader compilation remains a user check.

Executed results for this candidate:

- Release compilation and linking passed. A final Ninja check reports no work,
  connecting the candidate to the current build inputs. Existing separate Debug
  artifacts and all previous fog/720p artifacts were retained.
- The isolated WASM fog probe passes; its 36 synthetic samples across all four
  levels also pass independent Python verification. The 27 Python regressions,
  controlled storage/UI/launcher/fullscreen checks and existing isolated
  video-selection/video/config probes pass. Expected unsupported CRT diagnostics
  remain fatal in generated execution; generation inputs and files still verify.
- Runtime initialization, pthread pool, all four checked fog-level exports,
  972 packaged assets and writable MEMFS pass without calling game main. This is
  not an engine-startup or graphics test. No browser or game was executed.
- The verified previous project server was replaced on port 8001. HTTP reads of
  HTML, JS, WASM and data match all four manifest sizes/SHA-256 hashes and return
  the candidate build ID, no-store and pthread-isolation headers. Ignored
  `local/fog-levels/http-artifacts.json` records these checks; source/artifact
  fingerprints are in `local/fog-levels/source-state.json`.
- Existing SDK warnings about pthread memory growth and the large preload bundle
  remain; they are not new fog failures. `git diff --check` passes. No commit or
  push was made.

Existing CRT diagnostics (60 unsupported sites), Credits → More deferral and other
compatibility limitations are retained. No new resources or dependencies are added.

## Brief manual acceptance: one stationary scene

1. Open the main URL and confirm the candidate ID and 1280x720. Keep the existing
   car, High settings, Hometown scene, camera, position and weather. If migration
   preserved Off, keep that result recorded; set the **game's Fog to On** to make
   the non-Off density comparison possible.
2. In the launcher choose **Off → Original → Medium → High → Original**. Compare
   the same stationary scene in the same fullscreen/windowed state. Off should
   disable it; Medium/High should increase it; the final Original should return
   to its first appearance without accumulation. Check HUD/transparency for tint.
3. Leave the desired level selected, wait for **Saved locally**, then reload.
   The selector should retain it before Start. Game data/name/settings should
   remain present. Report any migration/save error without clearing site data.
4. Return the downloaded log and a brief appearance/persistence result. Paired
   Original/High images are useful if a discrepancy appears. No complete race or
   repeat capture of the old numerical verification is required.
