# NET-4E13D — Controlled experimental HOST11 Safari preview

## Release decision and exact URL

The directly applicable checks pass, including current HOST11-component native
readiness and six independent Loading components with **N=2**. No new failure
was observed. A new isolated experimental preview is staged under the explicitly
authorized NET-4E13D gate; the historical N3 bootstrap incident remains open and
is not treated as resolved or as a prerequisite for this N2 preview.

**Build:** `nfs3-net4e13d-host11-preview-20261115T163019Z`

**URL:**
<http://127.0.0.1:8001/glide3-game-preview/nfs3-net4e13d-host11-preview-20261115T163019Z/nfs3hp.html>

**Relay:** `ws://127.0.0.1:8004/net1`.

**Storage:** private temporary MEMFS, no IDBFS mount or import, no persistent
storage root. Open the same URL without `netRole` in both Safari instances;
original Create Game / Join Game chooses HOST / CLIENT automatically.

**NET-4E13 remains pending.** Neither successful headless components nor package
verification proves the real Race Results transition. No browser was opened,
no race was automated, and no runtime DLL binding/startup is claimed here.

## Unchanged policy

The verified source/profile is the NET-4E13B implementation:
`experiments/net4e13b/admission.h` and
`build/net4e13b-host11-profile-v2`. Its added admission remains exclusively:

- HOST, native participant count exactly2, captured original action3.
- CALL `0x4c594c → sub_4a6a10(20,11)`, pending PC `0x4a6ab0`.
- Authenticated explicit application/CPU/FS/thread/frame context, unchanged
  native membership, valid live peer1 connection, original phase11 and gate0,
  ACK11 unsatisfied, no cancellation/termination or nested admission context.
- Actual VM owner, depth1 and real contenders; existing graphical retirement,
  release and FIFO readmission, architectural/stack assertions and scope exits.

The generation overlay and original instruction encodings were reverified.
Action4/32, Finish7, Continue, all earlier admissions and every other role,
action, caller or session size are unchanged. The new build changes only
build/output metadata; no functional source or admission was edited.
`[NET-4E13B]` and the `net4e13b` snapshot retain their existing names intentionally.

References: [implementation](net4e13b-host11-race-results-fix.md),
[historical failure comparison](net4e13c-host11-validation-preview.md).

## Executed checks

Complete commands, exit codes, stdout/stderr and native snapshots are retained
in ignored `local/net4e13d-review-v1/`. Existing runners and PASS assertions were
used unchanged; no retry campaign or synthetic Ready/ACK was introduced.

| Check | Result |
|---|---|
| Fresh game configure/build | PASS; full compilation and link in `build/web-net4e13d-v1`, HOST11 enabled, original generated driver/resources, persistent storage OFF. |
| Current component target | PASS; existing current `build/net4e13b-components-v1` is up to date and retains its previous binary hashes. It contains HOST11 and atomic WebSocket initialization. |
| HOST11 predicate guards | 2,194 assertions PASS; exact positive/negative caller, role, N, action, arguments, pending state and guard decisions. No live action3 replay. |
| Native/profile verification | Five tests PASS; exact reversible scope, original executable bytes, manifest and unchanged prior policies. |
| Native resource configuration guards | Three tests PASS, including rejection of missing native inputs. |
| Fresh-build CPU regressions | Seven PASS: VM FIFO admission, pause/input, Glide3 threads, NET1 guest ABI, automatic roles, native lobby and configuration. |
| Whole Race Results headless capability | NOT_REPRODUCIBLE, expected exit3; no world or VM execution. |
| Packaging/HTTP | Five artifacts and manifest verified, HTTP200, exact size/SHA256 and isolation headers; three native resources extracted from the actual data bundle and hash-matched. |

### Directed current readiness and Loading N2

The six independent runs execute the **current HOST11 component binary**, not
one of NET-4E15's historical failing binaries. They share the original native
fixtures/resources and unchanged component runner:

```sh
../emsdk/node/24.19.0_64bit/bin/node scripts/run-net4e13b-loading.cjs \
  build/net4e13b-components-v1/net4e13b_loading.js \
  build/net4e8-fallback-fixture-v1 local/web-data-glide3-five-fog-v1 \
  local/net4e13d-review-v1/N2-source 2 C 1 source client-first
```

The same command was executed once for each component below, with a distinct
output directory. Existing output directories must not be overwritten when
repeating tests.

| Component | Original phases completed | Result |
|---|---|---|
| source | 15,16 | PASS |
| redistribute | 23,24 | PASS |
| done | 31 | PASS |
| scene | 13 | PASS |
| config | 3,4 | PASS |
| input | 5,6 | PASS |

Each run first completes authentic native frontend bootstrap, automatic roles,
Create/Join, original Ready input and Start. Both VMs record the two readiness
calls/exits; HOST consumes one original ACK per readiness leg. Each link has two
requests/two replies and zero queued bytes at that checkpoint. No readiness or
component timeout, inactive-peer or cancellation branch is used to pass. Final
instrumented calls/exits match. HOST11 remains inactive in these components.
`N2-summary.json` records these assertions.

This is component coverage, **not contiguous graphical Loading or a headless
race**. The harness still cannot execute the continuous original world and POST
confirmation route. Existing prior GPU results are retained; none were rerun
because this task prohibits browsers. No new visual acceptance is claimed.

## Package and relay verification

Staging used the existing `scripts/stage-glide3-game-preview.py`. The destination
was new; its five HTML/JS/WASM/data/symbol artifacts match the compiled build and
new `build-info.json`. HTTP bytes also match the manifest. The server returns
COOP `same-origin` and COEP `require-corp`, preserving threaded WASM isolation.
The main URL and earlier preview artifacts were not replaced.

Actual bundle entries match the previously validated native inputs:

| Entry | Bytes | SHA256 |
|---|---:|---|
| `/game/drivers/nglide/voodoo2a.dll` | 69120 | `f15f4f574ddd94b057c7b6e43c17c290d12baf9f362d34004c488487033c689b` |
| `/game/drivers/nglide/glide3x.dll` | 1425408 | `87842a85d1bfda4217e691a9d4412915c74905eed818c5a727e2f2d6b814edb6` |
| `/game/drivers/nglide/thrash.ini` | 166 | `e2c4e128a3c9dd7fb6cddf10a83e29613f70c392e8b938eac0577a66ff98022c` |

The compiled WASM also contains `modern_glide3_thrash.dll`. These are static
package/link checks; `bindLibraryPath` was not executed in this task. Historical
wrapper inclusion is not execution or translation of nGlide/D3D9.

The listening process on 8004 was verified read-only as
`node experiments/net4a/relay.cjs` (PID 30149 at verification). Its existing source
sets port 8004 and capacity3; this acceptance test uses only **two** participants.
An HTTP GET received the relay's expected 404 without WebSocket registration or
EA messages. No relay was restarted, changed or given fabricated responses.

## Known limitations and manual Safari acceptance

The two historical NET-4E15 N3 bootstrap failures are independent of HOST11;
their exact Ready failure cause remains unproved. They were neither retried nor
reclassified by this task. NET-4E13C's evidence remains unchanged. No N3 Race
Results or universal multiplayer/visual/performance claim follows from this
release. Later Finish7/results34/35 waits, if reached, require their own evidence.

Manual test:

1. Open the exact URL above in two Safari instances, without role parameters.
   HOST uses original Create Game, TCP/IP Client-Server; CLIENT joins
   `10.0.0.1`. Keep only these two participants for the HOST11 test.
2. Start the original race. Immediately select **Quit Race → Race Results on
   HOST**, using the game's original controls.
3. Observe both native transitions. Download both complete logs before reload,
   including if either instance blocks. Identify HOST/CLIENT through native
   role/machine fields rather than download suffixes.
4. When the native flow permits, separately verify the existing back-to-menu
   action4 route. The primary HOST11 test and action4 are different paths.

Acceptance needs the HOST's original ACK11 callback/publication/consumption,
native epilogue and `0x4c5951` continuation, followed by the expected transition
in both Safari instances. Fewer frozen frames or an incremented handoff counter
alone does not validate Race Results. No markers or console commands are needed.

## Integrity and modified files

Only this report is added outside ignored build/evidence directories. All 1,024
preexisting nonignored files retain their initial hashes. The 114 protected
artifacts, eight unrelated files and additional NET-4D3/4D4B preview checks match;
the earlier HOST11 binaries retain their hashes as well. Main/stable builds,
guard policies, renderer, persistence, saves, clocks, physics, callbacks and
protocol sources are unchanged. No real browser database was accessed.
`git diff --check` passes; branch `port-web`, checkpoint `2aebc321`, no commit or
push. Evidence: `checks.json`, `cpu-checks.json`, `N2-summary.json`,
`package-summary.json`, `native-resources.json`, `http-artifacts.json`,
`relay-check.json` and `integrity.json` in the private review directory.
