# GFX-DEFAULTS-1 + NET-2R/NET-2S integration checkpoint

## Scope and acceptance

Base: `101ad037e8183742f90aa9567d770be90c3a7e45`, `port-web`.
This checkpoint combines the already developed profiles without adding a new
renderer, protocol, physics, timing or VM scheduling change.

* GFX-DEFAULTS-1: user-confirmed Safari first-run defaults:1920x1080,
  Chrome/Shading On, Car Detail/Effects/Horizon/Rear View Detail High and View
  Distance Full. The native valid-record branch bypasses the defaults helper;
  legitimate lower/Off settings remain authoritative. No per-field presence
  bits exist, so truncated records are not treated as partial preferences.
* NET-2R: bilateral Finish7 admission at original `4c556e`, `(120,7)` only.
* NET-2S: HOST-only summary-exit admission at original `44e4f4`, `(40,33)` only.
  The user confirms that, after both players were arrested three times in Hot
  Pursuit, Race Summary no longer blocked. HOST reached the multiplayer lobby;
  CLIENT reached the initial game screen, leaving HOST alone. This validates
  removal of the observed retention, **not** bilateral return to one lobby or
  session preservation. The asymmetric exit remains undiagnosed and unchanged.

Detailed causal evidence and original-code audits remain in
[graphics defaults](graphics-defaults.md), [NET-2R diagnosis](net2r-hot-pursuit-exit-diagnosis.md),
[NET-2R implementation](net2r-hot-pursuit-client-barrier7.md) and
[NET-2S](net2s-host-race-summary-barrier33.md). Their historical pending statements
describe evidence at implementation time. No additional successful-session
packet counts or UI events are invented from later user acceptance.

## Composition and checks

The reproducible defaults generator derives a separate Glide3 generation;
the NET adapter then derives its exact overlays from that generation. Defaults
modify only the native loader fallback in part20; NET adapters affect different
parts. Removing the defaults helper/include recovers the original loader
translation byte-for-byte. The native valid-record bypass remains intact.
The combined profile compiles in a new ignored build directory; stable builds
and prior previews are never rebuilt or overwritten in place.

Fresh integration evidence is stored only under ignored
`local/integration-net3-review-v1/`:

* 38 NET Python checks and3 defaults checks pass. The initial generic unittest
  discovery invocation incorrectly passed `discover` as this fixture test's
  positional directory; explicit module invocation passes without editing tests.
* 320 paired Node/WASM cases pass:1,680 original barrier completions/callbacks
  across H/I/J/K/L/M/R/S, including inverse Finish7 and retained Summary33.
  No messages or ACKs are fabricated. The separate older-policy failure
  reproductions remain retained as historical evidence.
* Native defaults-loader decision, exactly eight modified words, CPU state,
  saved Low/Off records, repeated restoration and incompatible-header/version
  paths pass. File/default/audio services in that fixture are explicit doubles.
* Isolated storage tests preserve complete configuration bytes, including an
  explicit mode change and reload. No real IndexedDB database is accessed.
* VM/FIFO, pause input, guest threads/TLS/graphics ownership, configuration
  writer, persistence and Download log regressions pass. Node is the SDK's
  existing installation; initial missing-PATH invocations did not run tests.
* Existing GPU regressions from the immediately preceding unchanged NET-2S
  verification pass;29 THRASH RGBA sample records exactly match NET-2R.
  Renderer sources are unchanged. These are sampled probe results, not a
  full-frame race comparison or Windows visual parity.

All79 protected artifacts, plus the five GFX and five NET-2R preview artifacts,
and all eight unrelated source files retain their fingerprints. The principal
URL, existing previews, persistent saves, Glide2, FIFO, five Fog levels and
native clock/physics behavior remain unchanged.

## Explicit checkpoint inventory

The selected files are:

```
CMakeLists.txt
experiments/net1/barrier_admission.h
experiments/net2h/CMakeLists.txt
scripts/net2i_profile.py
scripts/prepare-net1-address-profile.py
scripts/prepare-net2p-finish-fixture.py
scripts/run-net2h-paired.cjs
scripts/generate-graphics-defaults-probe.py
scripts/generate-net2r-outcomes.py
scripts/prepare-graphics-defaults-profile.py
scripts/prepare-net2s-summary-fixture.py
src/nfs3hp/web_graphics_defaults.h
tests/net2h_paired.cpp
tests/test_net2p_profile.py
tests/graphics_defaults_storage.cjs
tests/net2r_outcomes.cpp
tests/test_graphics_defaults.py
tests/test_net2r_profile.py
tests/test_net2s_profile.py
tests/web_graphics_defaults.cpp
docs/graphics-defaults.md
docs/net2r-hot-pursuit-client-barrier7.md
docs/net2r-hot-pursuit-exit-diagnosis.md
docs/net2s-host-race-summary-barrier33.md
docs/gfx-net2rs-integration.md
```

No generated translations, binaries, game/patch resources, previews, Safari
logs, local audit outputs, credentials or saved data are selected. The eight
unrelated headless/space-review files are preserved outside staging. NET-3
implementation belongs to a subsequent uncommitted increment and is excluded.
