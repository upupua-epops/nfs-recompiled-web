# NET-4E15 — Minimal terminal scenario adapter

## Result and scope

Implemented a single Python CLI over the **unchanged existing Node/WASM
runners**. It selects pinned local artifacts, retains raw evidence, checks
scenario-specific native results and prints one compact JSON line. It never
initializes a racing world or invents a protocol response.

**Adapter tests: 15/15 pass. Real session/readiness/transport and Loading cases
were executed from terminal. One original Loading runner failed during Join
before its component; that failure is retained and reported as infrastructure,
not converted into a pass.** The exact matrix is below. No browser, build,
preview, user database or race was used.

Base and feasibility limits remain [NET-4E14](net4e14-headless-multiplayer-feasibility-audit.md).
Branch is `port-web` at `2aebc321510ad853b75c0c28bcc7e7c9cdb8181b`, plus the
preserved pending work. No existing harness or production file changes.

## Commands

Run from the repository root:

```sh
python3 -B tests/net_scenarios.py --players 3 --scenario sessions
python3 -B tests/net_scenarios.py --players 3 --scenario transport
python3 -B tests/net_scenarios.py --players 8 --scenario readiness
python3 -B tests/net_scenarios.py --players 3 --scenario loading
python3 -B tests/net_scenarios.py --players 3 --scenario loading --component input

python3 -B tests/net_scenarios.py --players 2 --scenario early_race_results
python3 -B tests/net_scenarios.py --players 3 --scenario client_leaves_race
```

The last two exit **3 / NOT_REPRODUCIBLE**, with no VM or relay started. They
are not successful tests of Quit or remaining-racer continuity.

Optional controls:

```sh
python3 -B tests/net_scenarios.py --players 3 --scenario readiness \
  --output local/my-new-readiness-run --timeout 120
```

Output must be a **new** directory strictly inside `local/`; old evidence is
never overwritten. Without `--output`, a unique directory is chosen. `--timeout`
is a supervisor wall-time budget **per original runner**, not a new guest
deadline or a synchronization delay. Loading `all` invokes six separate
prepared-session runs and stops on the first non-PASS.

Use `--node /path/to/existing/node` if needed. Otherwise the adapter uses Node
on PATH, or the sole existing `../emsdk/node/*/bin/node`. This environment used
the already installed Node24.19.0. Nothing is installed/downloaded. A sandbox
that denies loopback listeners will return `INFRASTRUCTURE_ERROR`; execution
needs permission to use the runners' ephemeral local relays.

## Supported coverage and artifacts

| Scenario | N | Existing runner / pinned executable | Acceptance and limitations |
| --- | --- | --- | --- |
| `sessions` |2,3,4,8|`run-net4d1-start.cjs`; `build/net4d1-harness-v1/net4d1_start.js`|Native Create/Join/Leave/Rejoin, coherent membership/options and deliberate whole-Start rejection before readiness. Checks native Leave observed in the timeline, restored identities/streams and zero reached barriers. Not the full frontend or a race.|
| `transport` |3 only|`run-net4a-transport.cjs`; `build/net4a-transport-v1/net4a_transport.js`|All three original registration modes, independent bidirectional streams, credit/half-close/loss/rejoin. Payloads are opaque test bytes, **not EA messages**. Other N returns NOT_REPRODUCIBLE because this runner hardcodes three endpoints.|
| `readiness` |2,3,4,8|`run-net4d2b-race.cjs`; `build/net4e10-matrix-net4d2b-harness-v3/net4d2b_race.js`|Mode C, authentic frontend preparation, complete original `49abd0`, two phase1 invocations, callbacks/ACKs and drained links. Uses the retained atomic-Ready rebuild. Not Loading/world execution.|
| `loading` |2,3,4,8|`run-net4d5b-loading.cjs`; `build/net4d5b-harness-v2/net4d5b_loading.js`|Mode C, request-first, one cycle; six independently invoked native components. No claim of continuous Loading or world.|

Loading components and original phases:

| `--component` | Native coverage after readiness |
| --- | --- |
|`source`|Original `49bab0` source-loop fragment; `49bb07/49bb83`, IDs15 through14+N|
|`redistribute`|Original redistribution-loop fragment; `49bc3b/49bc5c`, IDs23 through22+N|
|`done`|Argument/CALL fragment `49acea`, ID31; not the entire caller|
|`scene`|Argument/CALL fragment `474cae`, ID13; not actual scene construction|
|`config`|Whole original `4c5e80`, IDs3/4; original2192-byte copy|
|`input`|Original `4c63c0/4c63f0` initialization, IDs5/6; initial rings/credit, no active world consumer|
|`all` (default)|All six above, **separate sessions**, in that order|

Repeated `[1,1]` in the summary is each prepared session's two readiness calls,
not a new wire epoch or proof of a continuous twenty-plus-barrier race startup.
Per-run phases, explicit native scope, snapshots and result files preserve that
distinction. `nativeComponentsVerified` describes successful native coverage;
`requestedNativeScope` also identifies a failed component's intended coverage.

`tests/net_scenarios_profiles.json` records relative paths and SHA-256 for the
selected JS/WASM, fixture/header/image/manifest/build-input metadata, runner and
relevant helper/policy sources. Runners retain their own provenance checks.
Missing or mismatched inputs fail closed, without searching for a different
binary, rebuilding, rewriting hashes or substituting a fixture. `--profile`
allows a separately reviewed compatible schema1 manifest when artifacts are
legitimately regenerated; it is not an automatic migration/build mechanism.

Session and Loading executables are explicitly identified as **historical
pre-NET-4E10 binaries**. They were not rebuilt in this task; their bootstrap
limitations are not concealed. The readiness profile is the atomic-Ready
rebuild. No claim is made that all historical artifacts share that correction.

## Results, status and evidence

| JSON status | CLI exit | Meaning |
| --- | ---: | --- |
|`PASS`|0|Original runner exits0 **and** independent scenario checks pass, with complete child lifecycle/raw capture. It certifies only the named component coverage.|
|`FAIL`|1|Runner assertion fails or scenario evidence violates an expected invariant, even if the runner exited0.|
|`TIMEOUT`|2|Supervisor budget expires or original runner reports a command timeout. No native success is inferred; partial evidence is retained. This need not demonstrate a game deadlock.|
|`NOT_REPRODUCIBLE`|3|Requested coverage has no legitimate executable path in the existing harness, or standalone transport has the wrong N. No guest is launched.|
|`INFRASTRUCTURE_ERROR`|4|Missing/mismatched inputs, startup/relay/process/capture error, missing/incompatible evidence or another original-runner infrastructure failure.|

Invalid CLI syntax/output paths use argparse's normal usage error on stderr;
that is not a scenario result. For valid invocations stdout is exactly one JSON
object, not the detailed runner output. Original numeric exit codes remain in
`summary.json`; the adapter does not silently return that code as a different
status. Nonzero runner exit cannot be overridden by a stale `pass:true` result.

Representative final smoke output (absolute log path shortened here only):

```json
{"status":"PASS","scenario":"readiness","players":2,"componentsExecuted":["readiness"],"barriersChecked":[1,1],"durationSeconds":3.3513593750540167,"cause":"Original runner assertions and scenario-specific evidence checks passed","logs":".../local/net4e15-final-smoke-v1"}
```

Each invocation stores:

* Root `summary.json`: schema/status/cause/duration, adapter/profile/artifact
  identities, commands and original exit codes, verified components/phases,
  per-VM last available progress, capture completeness and file size/hash index.
* Each component's `stdout.log` and `stderr.log`: complete original controller
  streams redirected directly to files, without a Python capture-size bound.
* Unmodified runner `harness/result.json` or `results.json`, timelines and its
  existing per-VM logs. Those original logs may coalesce observations; they are
  not relabelled as complete raw streams.
* `raw/parent-...-child-...stdout/.stderr/.jsonl`: controller-side copies of
  every emitted child stdout/stderr byte, IPC observations and spawn/close
  outcomes. These preserve warnings/errors the old runner's log view coalesces.

The small Node preload wraps **process creation on the controller side** and
adds passive stream/IPC listeners. It calls the original `fork` once with the
same arguments; it never calls a WASM export, edits IPC, receives/sends EA data,
changes callbacks, or acquires VM/graphics locks. Writes are asynchronous on
the controller. Additional observation can perturb host scheduling; identical
interleaving or zero overhead is not promised.

“Complete” means emitted streams and captured IPC, not every native instruction
or recovery of events never emitted because an existing ring filled. Last
checkpoints remain historical samples with local timestamps, not live blocked
PCs or a calibrated global timeline. Failed runs use available partial results
and raw snapshots/command output; unavailable machine identity stays unknown.
Timeout/truncated capture is marked incomplete and retained. Successful runs
require spawn/close records for every expected child and both raw streams.
Controller termination signals after verified components are not claimed as
normal game shutdown.

The supervisor creates a process group only for its own invocation. On deadline
it terminates that group, with a bounded kill fallback; it never kills a preexisting
relay. It does not change guest clocks or deadlines, retry a native command,
replay a failed case, or add waits to game execution. Original orchestration
polling remains unchanged.

## Tests actually executed

### Adapter contracts

```sh
python3 -B -m unittest discover -s tests -p 'test_net_scenarios.py' -v
```

**15/15 pass**, final retained output in
`local/net4e15-final-review-v1/unit.{stdout,stderr}` and `unit-exit.json`.
Coverage includes all five statuses, nonzero exit despite valid result JSON,
zero exit without sufficient evidence, invalid native ACK/identity/result
counts, input fingerprints, wrong transport N, all world-dependent gates without
process launch, partial progress, fresh output paths and truncated captures.
A subprocess double tests deadline termination/log retention. A Node process
double emits **1,100,000 stdout bytes**, stderr and an IPC record: all are
byte-exact in the capture, with spawn/IPC/close records. These parser/process
doubles never enter a VM or produce EA packets/ACKs.

### Real existing harness executions

| Coverage | N | Actual result |
| --- | --- | --- |
|Native sessions / leave / rejoin|2,3,4,8|PASS each|
|Native readiness mode C|2,3,4,8|PASS each; two completed original calls and unique peer ACKs|
|Standalone transport|3|PASS all three original modes; 15 captured initial/rejoin processes|
|Loading, six independent components|2,3,8|PASS all six per N|
|Loading `source`|4|PASS|
|Loading `redistribute`|4|INFRASTRUCTURE_ERROR during Join, before its Loading component|
|Remaining four Loading components|4|Not run after that failed campaign case|
|Final adapter smoke|2|Readiness PASS with final adapter source|

Primary campaign: `local/net4e15-validation-v1/`, including its `results.json`
and every invocation's detailed output. Native N3 session acceptance also lives
in `local/net4e15-sessions-2e77703489d3/`. The independently pending N8 Loading
case is `local/net4e15-loading-N8-independent-v1/`; it does not replace or retry
the N4 failure. Final smoke: `local/net4e15-final-smoke-v1/`.

The preserved N4 failure is at
`loading-N4/redistribute/raw/parent-89031-child-2-89033.stderr`:

```text
NET4D1-UNAVAILABLE pc=0x444be0 eax=0xc2 edx=0x0 ebx=0xffffffff
... Methods::sub_444be0 ... Methods::sub_49e800 ...
```

The controller reports `Unexpected exit: N4D5B1`, exits1 and the adapter exits4.
This establishes an unprovided native UI boundary reached by Join, **not a
failed redistribution barrier**. Its underlying Join error and any relation to
historical Ready timing or observer overhead are not proved here. No native
code is changed to hide it, and this case was not rerun into a pass.

One initial readiness attempt was blocked by sandbox `listen EPERM` before VM
execution; its infrastructure result remains in
`local/net4e15-readiness-efcfe0374343/`. A later permission review failed without
executing the requested session test; after the user resumed, the normal review
allowed the local harness. Neither event is counted as a native test success.

Final parser reclassification of 30 retained runner results reproduces their
29 PASS /1 infrastructure classifications, without rerunning the guests or
rewriting old summaries:
`local/net4e15-final-review-v1/retained-reclassification.json`. The separate
final readiness smoke then also passed. This is **not an all-green N=2–8
Loading matrix**.

### Direct runner versus adapter

`local/net4e15-ab-v1/` retains a direct original readiness N3 run and the same
runner/executable/fixture/mode through the adapter. Both pass. Comparison checks:

* Native Start returns, native identities/player records/options match.
* Both readiness legs' ACK publication/consumption, CLIENT callbacks/replies/
  returns, barrier exits and completed link results match.
* All **16 observed original six-byte type4 frame records** match by endpoint,
  direction, stream and SHA-256.

`comparison.json`: `nativeResultsEqual=true`,
`originalType4FramesEqual=true`. Scheduling-dependent handoff totals/times are
not forced equal. This tests native result/byte equivalence for that component,
not image equivalence, race throughput or deterministic execution. No renderer
or synchronization code is touched.

## Explicit unavailable scenarios and remaining limits

`early_race_results`, `client_leaves_race`, `post_continue_freeze`,
`pause_continue`, and `full_race` return NOT_REPRODUCIBLE before loading inputs.
They need continuous authentic driver/resource/world/input execution, which the
NET-4E2A fixture has not reached. `_THRASH_setstate@8` remains the demonstrated
later dependency; no success-return driver is supplied.

In particular, POST/action3/barrier11 is not MAIN/action4/barrier32; socket loss
is not a native CLIENT Quit; component Loading does not validate a world; and
the post-Continue failure is not reproduced by two readiness barriers. N4/8 use
the already existing test-only relay capacity overlay. Nothing is enabled on
the live8004 relay or promoted to browser support.

Safari remains necessary for visual/full lifecycle acceptance until a legitimate
world-capable terminal executor exists. This task neither resolves NET-4E11/12/13
nor asks for a new manual race.

## Files and preservation

Only new files:

* `tests/net_scenarios.py`: CLI, provenance/coverage gates, process supervisor,
  independent result validation and compact/file summaries.
* `tests/net_scenarios_profiles.json`: four pinned existing-artifact profiles.
* `experiments/net4e15/capture.cjs`: passive child-stream/IPC evidence capture.
* `tests/test_net_scenarios.py`: adapter-only contract/process tests.
* This document.

Final fingerprint verification confirms **all 1,008 preexisting nonignored
files unchanged, all114 protected artifacts matching, and all eight foreign
files matching**; additional NET-4D3/4D4B checks also pass. No production,
admission, relay, VM, physics, clocks, graphics, callbacks or saved data changes.
No compilation, browser, preview, cleanup, commit or push. Python/Node syntax,
relative document references and `git diff --check` are checked before delivery.
