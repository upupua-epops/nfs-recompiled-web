# NET-2M — Explicit admission for original multiplayer Continue

## Status

Experimental implementation of the four Continue callsites audited in
[NET-2L](net2l-continue-diagnosis.md). Paired Node/WASM tests execute the actual
production admission helper, original EA callbacks and original9→1 barrier
sequence successfully. **At publication, complete Continue in two Safari instances
was pending manual validation. [NET-2N](net2n-safari-continue-validation.md) now
accepts two bilateral pause/resume cycles from the user's Safari logs and
functional confirmation.** Later client teardown and host-only cycles are
classified separately there. No production state, native response or ACK is
written to manufacture progress.

Baseline is `bc0ec6e56afc4756eaa4cdd797607aed69c79cab`, `port-web`, with the
existing uncommitted NET work preserved. NET-2K remains available unchanged.

## Native audit and authorized scope

The complete NET-2L report was reviewed. The local Modern executable retains
SHA-256 `240a083a78ac3b836f0bdf3fe643a1c6568c12eefa5a186a2f6edd808596dca6`.
The new audit checks799 instruction-byte records across frontend/control,
Continue dispatch, pause clearing and the three intervening reset functions.
Evidence: `local/net2m-review-v1/native-audit.json` and
`original-branches.txt`. No discrepancy requiring a different admission mechanism
was found in the four proposed sites.

| Role | Function / exact CALL | Native arguments | Original branch context |
| --- | --- | --- | --- |
| HOST | `4c5720` / `4c588d` | `(20,9)` | Multiplayer role branch `4c57b1`; action1 dispatch table at `4c5704` selects `4c5883`. Local Continue or original peer control may establish action1. |
| CLIENT | `4c5720` / `4c59f0` | `(20,9)` | Client branch `4c59b0`, original request9 comparison at `4c59dc`, setup at `4c59e6`. |
| HOST | `4c5720` / `4c58af` | `(20,1)` | Follows9, native control clears and `42d800` at `4c58a5`. |
| CLIENT | `4c5720` / `4c5a0c` | `(20,1)` | Follows9, native control clear and `42d800` at `4c5a02`. |

`42d800` invokes original `436d40` and `42d940`; both preserve EDX=1. The
original role-specific CALLs, argument setup, reset order and return instructions
remain byte-for-byte represented in the translation. The original frontend
`PSE_CONTINUE` mapping and post-return pause clears remain native, as established
in NET-2L. Barrier1 here is a Continue rendezvous, not a startup authorization.

## Narrow implementation diff

`experiments/net1/barrier_admission.h` adds `CallKind::Continue` and exactly
four role-specific `(site,20,phase)` rules. Rules now explicitly declare their
scope kind: the twelve startup rows retain Startup and `4c56c7` retains Runtime8.
Matching a phase number or pending PC alone still grants nothing.

Every admitted wait retains the existing requirements:

* Explicit scope bound to application, exact CPU, host thread, FS and native
  frame; original phase/timeout and role-specific callsite.
* HOST pending at `4a6ab0`, CLIENT at `4a6b87`; expected phase in the native
  frame, pending request/ACK and original peer/gate/session validity.
* Two-machine TCP session, no native cancellation or translated termination.
* Actual VM ownership, recursive depth exactly1 and real queued contenders.

The `admit` function body and `handoffQueuedVm` mechanism are unchanged. The new
rules reach the existing graphics retirement → outer release → FIFO readmission
path. No recursive partial unlock, new wait, sleep, pacing mechanism, clock
change or protocol operation is introduced. Release checks do not keep guest
references across the boundary. Existing native callback changes remain visible
after reacquisition.

The generator requires explicit `--continue-admission`, in addition to
`--runtime8-admission` and `--common-barrier-admission`. The default startup and
Runtime8 profiles still emit12 and13 scopes respectively. The new profile emits
17 static scopes; each endpoint uses its own two Continue sites. A fresh ignored
profile is required rather than overwriting NET-2K's verified generated files.
Stripping the added scopes/passive checkpoints exactly recovers the input C++;
no generated translation is hand-edited.

No restart, quit, other runtime action, barrier or callsite is added.

## Bounded diagnostics and acceptance evidence

The existing `[net2i-barriers]` snapshot advances to schema3 and policy
`audited-startup-runtime8-continue-v3`. It retains the Runtime8 fields, adds
the four per-site counters, globally observed phase9 callbacks and a
`continue` array for phases9 and1: calls, scope exits and native returns.
Global phase1 callback counts also include startup; use event chronology and
the explicit Continue callsites to distinguish them.

Native consumption/return events inside a Continue scope include its exact
callsite. New passive markers after original phase1 returns (`4c58b4`, `4c5a11`)
and after native pause clears (`4c4c37`) record native pause flags, cancellation
and world ticks. They are armed by a real scoped native phase1 return and bounded
per cycle. Existing race/graphics/transport snapshots supply subsequent world,
clock, presentation, VM and byte progress. Histories remain bounded128 records,
with nonblocking publication and diagnostic-drop reporting. No draw/frame trace
or new per-update timer is added.

A native return or scope exit alone is not success: cancellation and subsequent
native flags/progress must also be checked. For the first successful single
cycle from the previously observed13-call baseline, two more actual calls per
endpoint are expected; static17-site coverage is not17 invocations per endpoint.

## Tests and results

The real-production Continue fixture reuses the NET-2L native caller fragments,
whole barriers, native stream framing, dispatcher and callbacks. It includes
the actual intervening reset functions with explicitly empty valid object/event
lists. Its allocator is a declared functioning MemMap test boundary. It is not
a replay of the frontend, nonempty game queues or the whole race.

| Variant rebuilt against current code | Retention cases + admitted sequences | Original native barriers / callbacks |
| --- | --- | --- |
| NET-2M actual Continue policy | 20 +20 | 160 /160 |
| NET-2L historical test-only Continue | 20 +20 | 160 /160 |
| NET-2K actual Runtime8 policy | 20 +20 | 80 /80 |
| NET-2J historical test-only Runtime8 | 20 +20 | 80 /80 |
| NET-2I actual startup policy | 20 +20 twelve-invocation sequences | 520 /520 |
| NET-2H historical full component | 20 +20 twelve-invocation sequences | 520 /520 |

NET-2M retained cases first hold HOST at9 with its original six-byte response
queued, then hold CLIENT at1 with the host's original six-byte request queued.
Each witness requires at least512 further native polls with a queued receiver.
After test control permits the real admission helper, original callbacks
publish/consume ACK9 and request1, CLIENT sends the original response1, and
HOST publishes/consumes ACK1. Both native functions return without cancellation.
Each endpoint sends/receives/consumes12 bytes, leaving0 pending. Framed data
are `000404000900` then `000404000100` in each direction, without relay padding
normalization or synthetic ACKs.

The40 NET-2M pairs record525 paired handoffs, excluding the separate cancellation
unit. That count depends on contention and predicts neither Safari handoffs nor
performance. Each endpoint case checks66–74 guards. Whole CPU state and280
caller-frame bytes survive each handoff; callee-saved ABI, recursive ownership,
retirement ordering, balanced critical sections and cleanup pass. The native
clock stays0 in this component, without writes or fake deadline advancement.

Harness scope counters also include deliberately constructed negative contexts
and the separate cancellation unit. Use the original completion/callback events
and the per-phase native-return counters for the actual paired sequence; do not
interpret every test scope construction as an additional native barrier call.

Controls include wrong scope kind/caller/PC/timeout/phase/role, startup phase1
versus Continue1, already-satisfied ACK/request, missing peer/session, foreign
CPU/thread/FS/frame, termination, recursion2, no contenders and native cancellation
before/during admission. Historical Startup/Runtime8 contexts cannot activate
the four Continue rules. NET-2L's old header-absence assertion is necessarily
replaced by a no-implicit-generation assertion; its native retained-wait and
wrong-kind controls remain and were rerun, not removed.

Final component evidence is in `local/net2m-paired-final-v1/`; historical results
are in `local/net2m-net2{h,i,j,k,l}-regression-v1/` and summarized in
`local/net2m-review-v1/paired-summary.json`. The new four Python tests verify
exact contexts, original instruction bytes, profile gating and real callback/
transport outcomes. Existing NET-1 and NET-2H/I/J/K/L Python checks pass.

Full game compilation/link and12 freshly rebuilt Node/WASM regressions pass:
NET-1 guest/address/connect, lobby observer, transition observer, FIFO VM
admission, pause input, Glide3 thread ownership, range validation, configuration,
video and Fog. Persistence/controller, temporary/persistent launcher, graphics
launcher and reliable log-download Node suites pass with isolated doubles;
no user database is accessed. The real loopback relay suite passes unchanged.
CPU draw, Fog and precision contract tests also pass.

Safari executed the **existing isolated graphics probe**, with evidence saved
only under new `local/net2m-review-v1/gpu/`: context/open/close, LFB read/write/
finish and29 GPU samples through the real THRASH DLL pass. This checks the
unchanged graphics backend; it does not exercise new Continue admission with a
live game GPU lease, prove pixel identity of a resumed race or validate Windows
visual parity. No game or race was run by the agent. The shared release-hook/
thread tests separately verify ownership ordering. Native clocks/physics and
Draw/Dispatch sampling are unchanged.

Only existing SDK pthread/growing-memory and large-asset-package warnings remain.
Staging uses the already installed Capstone environment; no dependency was installed.

## Independent preview and one manual session

Build: **`nfs3-net2m-continue-preview-20261110T220353Z`**.
Build/profile: `build/web-net2m-v1`, `build/net2m-continue-profile-v1`.
Fixture/harness: `build/net2m-continue-fixture-v1`, `build/net2m-paired-wasm-v1`.

HOST:
`http://127.0.0.1:8001/glide3-game-preview/nfs3-net2m-continue-preview-20261110T220353Z/nfs3hp.html?netRole=host`

CLIENT:
`http://127.0.0.1:8001/glide3-game-preview/nfs3-net2m-continue-preview-20261110T220353Z/nfs3hp.html?netRole=client`

One new preview directory only, temporary MEMFS. No IndexedDB mount, migration,
read or write. The bundle is byte-identical to NET-2K's resource bundle.
HTML/JS/WASM/manifest HTTP contents match their build hashes, `.data` length
matches, and COOP/COEP headers remain present. The existing relay is available
at `ws://127.0.0.1:8002/net1` with no source change.

1. Close previous NET sessions to release relay roles. Open the two URLs in
   separate Safari instances/windows and use the established original TCP/IP
   lobby flow, with virtual HOST `10.0.0.1`.
2. Enter a race and confirm both endpoints progress. On CLIENT, press Esc once
   and select the original **Continue** option.
3. Observe whether both return to the race, world motion/HUD time and presentation
   advance. Let them run for a few seconds and download both logs before reload.
   If a different wait freezes, download both and stop rather than retrying other
   menu actions. No full race, marker, console or manual stopwatch is needed.

Identify the two files as
`nfs3-net2m-continue-preview-20261110T220353Z-host-browser-log.txt` and
`nfs3-net2m-continue-preview-20261110T220353Z-client-browser-log.txt`.
Need original9/1 callback/publication/consumption/return evidence, native pause
clear and subsequent world/clock/presentation progress at **both** endpoints.
ACK9 alone, all scoped calls exiting, or the Node result alone does not validate
Continue. Any new native wait is a separate limit requiring review.

## Files, diff and integrity

Production changes relative to the NET-2M starting snapshot:

* `experiments/net1/barrier_admission.h`: four rules, explicit Continue kind and
  bounded native continuation evidence; existing `admit`/handoff logic preserved.
* `scripts/net2i_profile.py`, `scripts/prepare-net1-address-profile.py`: explicit
  opt-in scopes/checkpoints and manifest; old flag combinations preserve behavior.
* `cmake/Web.cmake`: separate NET-2M notice only.

Test changes: shared fixture generator, NET-2L wrapper, isolated harness CMake,
paired C++ test/runner and NET-2L no-implicit-activation assertion; new
`scripts/prepare-net2m-continue-fixture.py`, `tests/test_net2m_profile.py`.
Documentation: this report, NET-2L follow-up link and NET-1 milestone status.
Scoped before/after diffs are in ignored `local/net2m-review-v1/diff/`, using
snapshots taken before this increment rather than including earlier pending work.

All69 previously protected artifacts and the eight unrelated files retain their
hashes. Of318 NET-2K production-source fingerprints,316 are unchanged; only the
authorized policy header and web notice differ. New five-artifact preview and
its318 source fingerprints match the recorded build manifest. Main URL, stable
Glide2/Glide3 artifacts, original generated inputs, resources, save data, VM FIFO,
renderer, physics and clocks are preserved. HEAD remains `bc0ec6e` on `port-web`,
index empty. Existing pending work is retained. No cleanup, commit or push.
