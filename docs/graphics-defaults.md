# GFX-DEFAULTS-1: first-run Glide3 graphics settings

## Scope and native contract

This isolated Glide3 profile changes initial settings only. It does not change
rendering, supported modes, physics, timers, networking, FIFO admission, Fog,
save formats or storage transactions. Glide2 keeps its existing defaults and
translation: native 1920x1080 is currently a Glide3 capability.

The pinned Modern 1.6.1 executable has SHA-256
`240a083a78ac3b836f0bdf3fe643a1c6568c12eefa5a186a2f6edd808596dca6`.
`sub_472980` (also reached through translated alias `sub_47295a`) loads
`fedata/config/config.dat`, a fixed 0x20f0-byte record at guest 0x6fbb40.
The native loader checks the file length at 0x472a1a, the record header at
0x472aac, and version bytes at 0x472ab8..0x472ac4. An accepted current record
calls `sub_472230`, then jumps from 0x472acb to 0x472aeb, bypassing defaults.
The original version predicate accepts AH=0 and AL>=6; it is not replaced by a
new validator.

Missing/invalid records take the native whole-record fallback `sub_472404`.
Incompatible graphics versions take the existing header/graphics-default path.
`sub_472d10` chooses hardware-dependent graphics defaults and may replace the
earlier values set by `sub_472404`. The adapter therefore runs at **0x472adc,
after `sub_472d10` returns**, on this fallback path only. It is not installed in
the general hardware-default routine or in menu reset/cancel handlers.

There are no per-option presence bits in this record. A complete accepted
record is authoritative, even when a setting is zero, Low or Off. A truncated
record is not a supported partial configuration. No new inference of absence,
per-field migration or value-based overwrite is introduced. Native handling of
legacy/incompatible records remains in place; the existing browser restoration
validator continues to block invalid/corrupt stored payloads before Start.

## Verified representations

The original menu bindings at 0x556564 and 0x5566cc..0x556730 associate the
following guest fields with their native lists. The lists contain 16-bit text
IDs; their English resource values are checked directly by
`tests/test_graphics_defaults.py`, rather than inferred from their names.

| Setting | Guest field | New default | Native representation |
| --- | --- | --- | --- |
| Screen Size | 0x6fbc18 | 1920x1080 | width in low 16 bits, height in high 16 bits; 0x04380780 |
| Car Chrome (`carchrome`) | 0x6fbc24 | On | 1; list Off, On |
| Car Shading (`carlight`) | 0x6fbc20 | On | 1; list Off, On |
| Car Detail (`cardetail`) | 0x6fbc1c | High | 0; list High, Medium, Low |
| Special Effects (`sfxlevel`) | 0x6fbc30 | High | 0; list High, Low, Off |
| Horizon (`hrzlevel`) | 0x6fbc2c | High | 0; list High, Low, Off |
| Rear View Detail (`mirrorlevel`) | 0x6fd1d8 | High | 0; list High, Medium, Low |
| View Distance (`viewlevel`) | 0x6fbc28 | Full | 0; list Full, Far, Medium, Close |

Only these eight words change. The existing preference flags at 0x6fbc14,
derived mode globals, Fog preference and all other configuration bytes are
untouched. The existing `sub_448394` / `sub_4bedcc` path resolves packed
dimensions against the real mode table; opening/confirming the Graphics menu
continues to use the original selection logic. No new enum or CSS resolution
is introduced.

## Reproducible integration and persistence

`scripts/prepare-graphics-defaults-profile.py` validates an existing Glide3
generation and derives a **new** ignored directory. It inserts the helper at
both verified loader aliases, retains every original instruction, and records
source, adapter and output fingerprints in the integration manifest. Repeated
adaptation or changed anchors are rejected. Neither the PE nor generated
reference files are edited in place.

The helper in `src/nfs3hp/web_graphics_defaults.h` validates the complete guest
record range and writes the eight fields without touching CPU state. It does
not open/write files or request a save. The native writer `sub_472820`, menu
Done/Cancel semantics and IDBFS queue remain unchanged. Valid restored settings
bypass the helper, and no startup rewrite is requested. Saving an explicit
change still requires native confirmation and then an actual storage commit.

The preview uses **temporary MEMFS**, no IDBFS mount or real saved data. Reload
of this preview intentionally starts fresh; it is not a persistence test.
Storage regression tests use isolated in-memory transaction/lock doubles and
never open the user's databases.

## Verification

- Complete Release game build and link succeeded in `build/web-gfx-defaults-v1`.
- Three Python tests verify PE bytes, native option bindings/labels, adapter
  reversibility, duplicate application and changed-anchor rejection.
- Node/WASM executes the real translated decision instructions from
  0x472aac..0x472aeb with explicit doubles for file/default/control/audio
  services. It checks first-run defaults, exactly eight modified words, CPU
  preservation, accepted lower/Off settings, repeated byte-for-byte restores,
  and native incompatible-version/header fallbacks. This is not full native
  file I/O or interactive game validation.
- The existing storage controller passes empty-store/no-fabricated-config,
  exact configuration bytes, explicit mode change and restore tests. Existing
  tests cover serialization, errors, corruption/schema barriers, locks and
  uncertain transaction outcomes. No persistence implementation changed.
- Node/WASM regressions pass: configuration writer ABI, Glide2 video layouts,
  Fog/menu confirmation and cancellation, memory protection/ranges, textures,
  modern API, FIFO admission, pause input and real guest threads/TLS.
- Launcher, log download, temporary/persistent profiles and five-Fog preference
  regressions pass. Native video-selection and Fog-resource Python tests pass.
- Existing Full HD Safari GPU probe
  `nfs-glide3-1080-probe-20261102-v1` passes contracts, 29 THRASH texture/color/
  alpha/depth samples, and five-mode native selection/Done/reopen/cancel with
  640->720->1080->720->640 GPU/LFB/presentation transitions. These are existing
  renderer binaries, not proof that the new defaults are visually selected.
  An initial attempt with the historical 720p probe passed its own four-mode
  run but failed the current runner's five-mode assertion; the matching Full
  HD probe passes without changing either artifact or test expectations.
- The new preview starts in Safari with Start only and no fatal error during
  the 15-second observation. Its introductory surface is 640x480 and its native
  enumeration exposes all five modes. This startup surface does not validate
  the later race resolution or the displayed Graphics selection.
- SHA-256 checks preserve all 79 protected artifacts and eight unrelated files.
  Existing production files remain byte-identical; the only modified tracked
  file is CMakeLists.txt for the optional test target. The runtime policy and
  reproducible adapter are new files. No commit or push was made.

Local evidence is retained under `local/gfx-defaults-review-v1/` (not for Git).
No race is started automatically. Final visual confirmation is manual.

## Preview and manual acceptance

The user subsequently confirmed this first-run profile working in Safari.
This acceptance does not authorize replacing valid saved configurations. Their
complete-record bypass and exact byte preservation remain mandatory and are
covered by the native-loader and isolated storage regressions above. No user
database is opened for automated verification.

Build: `nfs3-glide3-graphics-defaults-preview-20261111T025617Z`.

URL:
<http://127.0.0.1:8001/glide3-game-preview/nfs3-glide3-graphics-defaults-preview-20261111T025617Z/nfs3hp.html>

1. Start the temporary session and open Options -> Graphics. Confirm Screen
   Size 1920, Chrome/Shading On, all requested detail settings High and View
   Distance Full. A single screenshot plus Download log is sufficient.
2. Optionally change one setting to Low/Off, confirm, reopen Graphics and check
   that the choice remains selected for this session. Reloading this MEMFS
   preview intentionally returns to first-run defaults.

Existing real persisted preferences have not been modified or tested by opening
their databases. Their preservation is covered by the native branch and storage
tests above; manual persistent-profile acceptance is distinct from this preview.
