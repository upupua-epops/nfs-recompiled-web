# NET-4D1B — Native frontend bootstrap and N-VM readiness barriers

## Result and acceptance boundary

**The minimal native preparation needed by the two initial readiness barriers
now runs for N=2,3,4,8.** Original code loads the real car catalog, parses the
original multiplayer menu, activates its actual `racenow` widget and publishes
native player records. No ready flag, machine/player record, car table, EA
message, ACK or native return value is fabricated.

* **N=2:** complete original `sub_49abd0` returns1 on both machines, after its
  two original barrier calls and original callbacks/ACK consumption.
* **N=3:** the NET-4C stall is reproduced. Both CLIENTS answer the first request
  and enter the second barrier; HOST retains VM in its first barrier with the
  original player refresh and response queued independently on each connection.
* **N=4/8:** the same first blocking point is observed for all remote peers.
  The unchanged production policy performs no barrier handoffs at these sizes.

This is **not the entire frontend, track/car race loading or a race simulation**.
No display, THRASH/WebGL context, hardware-dependent graphics defaults, full
configuration restoration, physical SDL keyboard navigation, camera or rendering
is exercised. Native callbacks receive legitimate Enter input directly, on the
enabled widget produced by the original resource parser. The subsequent
`49acd0/49bab0` resource synchronization and its indexed barriers are not run.
No new admission policy, Safari preview or N-machine browser race is enabled.

Base remains published `port-web`,
`2aebc321510ad853b75c0c28bcc7e7c9cdb8181b`.

## Original flow and why NET-4D1 returned zero

The original executable remains pinned to SHA-256
`240a083a78ac3b836f0bdf3fe643a1c6568c12eefa5a186a2f6edd808596dca6`.
Source references below use
`build/modern-glide3-game-generation-1080-v1/`; native PCs are the stable anchors.
The new fixture checks **39,776 original instruction encodings**, with zero
mismatches, plus the independently checked CRT caller prefix. It selects802
whole generated functions and registers807 methods; it does not replace the
original executable or its generation.

| Original path / source | Meaning and use in the harness |
| --- | --- |
| `5158a0..5158e5` exclusive, `.49.cpp:20183` | Exact native CRT entry prefix, including real `4ff338` initialization and initializer-table calls. Its stack storage remains alive throughout the test thread. A separately named helper executes these original instructions; it is **not registered as a replacement** for the executable entry or WinMain. The later `524290` call/WinMain is not executed. |
| `4a6e10`, `.27.cpp:14140`; `4a6e68`, `:14425`; `4a6ec4`, `:14669` | Original WinMain order at `4a3e3f/44/49`: derive INI path, language and resource directories. Native code derives `.\gamedata\carmodel\` at `7a28b4`; the harness never writes it. |
| `43bcf0 → 439d90`, `.10.cpp:2999` for the loader | Original asset-startup siblings at `4b5cf6/fb`. Enumerate car directories, read original metadata/CAR.VIV, insert through `438b90`, sort/filter and derive metadata. Result:16 genuine catalog entries. The original loader's observed EAX0 is its normal successful path, not an invented Boolean success. |
| `438bd0`, `439a50`, `439520` | Native count, selected-car lookup and 16-byte car identifier view. The selected ordinal remains the native initial0; it resolves to real metadata rather than NULL. All16 identifier views are checked in the standalone asset probe. No car selection or metadata blob is written by C++. |
| `4d1750`, `.33.cpp:4990` | Load authentic English text. This is the text-loader call used by the original menu frontend at `44b28a`. No fake text-table pointer is installed. |
| `449510`, `.14.cpp:1473`; `442a40`, `.12.cpp:10920` | Parse authentic `mainmult.mnu` (same original parser entry at `44b2cc`), create29 native menu descriptors and look up `racenow` in the actual parsed widget table. It is enabled, has no dropdown and no overriding activation callback. No mock menu object is constructed. |
| `49e5f0`, `49e9d0`, `49ea70`, `49e800` | Reused original Create/Join provider/address/session path from NET-4B/D1. Automatic role hooks and the proven address ABI adapter are unchanged. Native topology is verified as **Client-Server1** on every endpoint. |
| `49a520`, `.25.cpp:4453` | Full native lobby update, rather than the former transport/session-only `49eae0`. It invokes `49eae0`, selects native player slots, derives car/color fields and calls `49a8e0` when publication is needed. |
| `49a8e0`, `.25.cpp:5361` | Original producer of96-byte player records and their publication through `4a60e0`. Name comes from the test's legitimate name input; slot/machine, car ID, manufacturer/model, colors and ready byte are derived by native code. Observed selected-car labels are Aston Martin/DB7; no GL/TMU identifier is used to infer them. |
| `461270`, `.18.cpp:10467` | Original activation with EBX13 (Enter), EAX the parsed widget. CLIENT toggles `6fd508`. HOST calls `49ab60` first and sets it only when remote players are ready. The premature HOST activation is tested and leaves it0. EAX0 is an ordinary UI action code here, **not evidence that the input failed**. |
| `49abd0`, `.25.cpp:6129` | Whole original Start gate. HOST requires a mapped ready record per machine; CLIENT returns0 while original request1 is absent. After the checks, it refreshes its player record and executes `49acb1 (60,1)`, then `49acc0 (30,1)`. No caller fragment bypasses those checks. |

NET-4D1 stopped at HOST `49ac38`: player+8 was0. CLIENT stopped at `49ac78`:
request1 had not been published. Its safe `439a50` lookup returned NULL because
the catalog had never been loaded. Those were missing harness prerequisites.
The retained NET-4D1 executable still reproduces that old preflight rejection
when the new compile-time test extension is absent.

### Inputs, derived state and configuration limits

Only names, HOST-address text, normal Create/Join commands and Enter actions are
test inputs. Names are distinct and within the original ten-character limit.
Native functions assign machine IDs, connections, player slots, car metadata,
session membership, ready flags and original requests/replies.

Native race-option scalars start with the PE-initial values and are serialized
by original `49aa80`; all40 published bytes and all eight player records are
verified equal across endpoints, as are session bytes apart from the original
recipient-local index. No `config.dat` is invented/copied, and no user settings
or save is loaded. These are **controlled initial-option component tests**, not
proof of the same circuit/weather/graphics configuration as the Safari session.
The original full configuration reader `472980` and its hardware-dependent
`472d10 → 448394/4bedcc` defaults path are not replaced or claimed covered.
The current selected car is a real native initial selection; changing cars
through the visible selection screen is not tested.

The enclosing original `4b5c00` also initializes the driver/display and
DirectInput (`434f20`, before the asset siblings). This harness does not replay
that whole caller: it executes the genuine asset/text/menu and lobby routines
in their dependency order, without supplying fictional display/input successes.
“Bootstrap complete” here means the minimal logical preparation for the two
Start barriers, not a complete headless execution of graphical WinMain.

## Authentic resources and isolation

The read-only input dataset is `local/web-data-glide3-five-fog-v1`. Each process
copies resources into its own MEMFS: car-model tree, `nfs3.ini`, menu resources
and `fedata/text/text.eng`. The menu probe stages179 files,89,700,294 bytes;
the catalog-only probe stages98. Staging is not proof that every file was used.
Actual native catalog insertions, metadata and widget creation provide the
separate execution evidence. Optional loose `car.fec` and absent first-run
car-specification files follow the original fallback paths; no replacement
payload is manufactured to suppress those diagnostics.

No host filesystem is mounted into WASM. Empty MEMFS directories are prepared
for native first-run writes, without creating configuration/save payloads.
There is no IndexedDB mount, restoration, migration or synchronization.
File names, sizes and SHA-256 values are recorded locally. Copied resource
bytes, persistent user data and raw Safari logs are not added to Git.

The existing NET-4D1 test-only capacity overlay provides an ephemeral loopback
relay for N=2..8. Only child-test WebSocket URLs are redirected. The stable
relay, live8004 service, default two-browser profile and experimental Safari
profiles remain unchanged. No byte transport, credit, stream limit or native
deadline is modified. Existing seven simultaneous HOST links suffice at N=8.

## Harness corrections and explicit boundaries

The initial dependency probes exposed **test infrastructure** omissions:

1. Original CRT callbacks reached through the PE tables were absent from the
   fixture registration. The generator now follows verified read-only indirect
   slots and the original initializer table, preserving the translated bodies.
   `4ff0f4` really contains RET; it is not a newly invented no-op. Runtime-written
   callbacks are supplied by executed original initializers, not C++ assignments.
2. Property-parser jump-table entries `449371/449383` are separate original
   translated entries, while the other cases are local labels. The seven-entry
   original table at `449218` is checked and registered accordingly. No new
   emulator instruction or production generator change is made.
3. Standalone test allocator owners were surviving `App` destruction even
   though `MemMap::fini` already deletes registered maps. Releasing those test
   owners **before** application teardown fixes the double deletion. Catalog
   and menu probes now exit0 without the earlier shutdown abort. That abort was
   not evidence of a defective car file or a production allocator failure.
4. An N3 diagnostic run used the inherited guest-thread call to main-runtime-only
   `receiveSnapshot`, racing its shared published string with the delayed main
   publisher and producing invalid JSON. Only the NET-4D1B test variant removes
   that guest call. Transport snapshots are exported/copied on the Node main
   runtime, outside the VM lock; production transport/publishing code is unchanged.
  Child disconnect/error handling is bounded so a failed controller cannot
  leave this test's workers running. The first controller exception occurred
  before it could write `result.json`; its console failure is not a validation
  pass. Subsequent runs use the corrected main-runtime snapshot path.

The fixture retains five explicit boundaries: `401010`, `439a10`, `444be0`,
and the inherited real MemMap allocation/free test adapters `4e1620/4e1890`.
Unavailable paths fail explicitly; none is replaced with a game-success return.
No production CRT expansion, DirectInput workaround, display capability or
graphics stub is introduced. The existing SDK mprotect warning/host-protection
limitation remains unchanged; repeated identical warnings are coalesced only in
the controller's saved stderr, with their count retained and other errors kept.

## Measured N matrix

Final evidence: `local/net4d1b-review-v1/n{2,3,4,8}-acceptance/`. Each size also has
earlier successful runs; failed infrastructure probes are retained separately.

| N | Catalog / actual prepared records | HOST Start / scopes | Each CLIENT Start / scopes | First blocking point | Pending at HOST |
| --- | --- | --- | --- | --- | --- |
| 2 | 16 per VM /2 coherent ready records | Returns1;2 calls,2 exits | Returns1;2 calls,2 exits | None in these two barriers | No unresolved readiness ACK |
| 3 | 16 per VM /3 coherent ready records | Pending;1 call,0 exits | Pending;2 calls,1 exit | HOST `4a6ab0`, CLIENTS `4a6b87`, both identifier1 | Two independent104-byte queues |
| 4 | 16 per VM /4 coherent ready records | Pending;1 call,0 exits | Pending;2 calls,1 exit | Same first readiness leg | Three independent104-byte queues |
| 8 | 16 per VM /8 coherent ready records | Pending;1 call,0 exits | Pending;2 calls,1 exit | Same first readiness leg | Seven independent104-byte queues |

For N>2, handoffs are0, recursion skips0 and all observed wait owners have
depth1 with real contenders. HOST's original receiver entry `4df730` is in
stage3: transport woke, acquiring VM; wake count is exactly one ahead of
readmission. HOST has no phase1 type4 callback/ACK consumption; each CLIENT has
one original type4 callback and has returned from its first barrier.
Two snapshots250 ms apart verify the local native wait clocks are unchanged.
This diagnoses the barrier clock, **not race simulation speed**.

N2 consumes two original HOST ACKs and completes both original requests/callbacks
at both ends. Handoff counts vary with scheduling; they are not fixed performance
or protocol expectations. No timeout, cancellation or inactive-peer exit is used
to produce the successful N2 return or the N>2 expected-stall result.

The controller's2.5-second observation/watchdog is external test orchestration.
It does not change native clocks, deadlines or pacing. After taking snapshots,
it stops its own isolated processes; a pending Start is **not recorded as a
native return**. No graceful N-machine race shutdown is claimed.

## Correlated N3 evidence and comparison with Safari NET-4C

Example from `n3-guarded/`. Times are monotonic **controller receipt/completion
milliseconds**, not calibrated guest-instruction or one-way network latency:

| Time ms | Native observation |
| ---: | --- |
| 875.242 | HOST Create returns1. |
| 940.454 /1004.518 | CLIENT1/CLIENT2 Join return1 with distinct native machine IDs. |
| 1019.221 | Premature HOST Enter leaves native ready input0, by original `49ab60` check. |
| 1019.823 /1020.373 | CLIENT Enter sets each native ready input1. Original lobby updates publish their records. |
| 1033.550 | HOST Enter now sets1. Coherent complete ready records are observed on all three. |
| 1046.146 /.290 | HOST sends original six-byte request1 on streams65536/65537. |
| 1046.300 /.469 | The respective CLIENT transports receive those exact bytes. |
| 1050.467 /.492 | CLIENT2/CLIENT1 send original six-byte responses after their native callbacks. |
| 1050.534 /.641 | HOST receives them on65537/65536 respectively. |
| Final observation | HOST still in the first barrier; CLIENTS in the second. HOST receiver awaits VM and has not consumed either queued record/response. |

Each pending stream ends with original framed **type3 player refresh98 bytes +
type4 response6 bytes**, verified against that CLIENT's sent payload hashes and
its Accepted-address/source-port → Connected-stream mapping.104 is the measured
composition for this workload, not a fixed protocol packet size.

The six-byte response is `000404f90100`, FNV-1a32 **1032427787**, matching the
NET-4C Safari witness. HOST ACK arrays remain0. Representative final PCs/clocks:
HOST `4a6ab0`, clock107/deadline7787; CLIENT1 `4a6b87`,70/3910; CLIENT2
`4a6b87`,33/3873. Owners hold depth1 with two contenders for approximately2.63s.
Other runs have different timing/thread addresses, with the same native stages.

The test command's guest entry is `600000`, rather than Safari's complete
`4f7fa0` startup thread. The receiver still runs the original `4df730` entry.
Identity uses `(VM name, native machine ID, thread)`; identical numeric thread
addresses in separate WASM memories do not identify the same thread.

**Cause matches NET-4C:** the current common policy requires machineCount2 and
thus rejects handoff for N3/4/8 despite valid callsite/frame/role, a real pending
condition, depth1 and contenders. HOST cannot admit its receiver to process the
already-arrived original responses. CLIENTS legitimately wait for the next
request in `49acc0`; they did not require HOST's global completion before
returning from their first call. There is no demonstrated transport loss or
new FIFO defect, and no protocol/ACK fix is justified.

## Reproduction and regression results

```sh
source ../emsdk/emsdk_env.sh
export EM_CACHE="$PWD/local/emscripten-cache"
export EM_PORTS="$PWD/local/emscripten-ports"
export PYTHONDONTWRITEBYTECODE=1

local/modern-tools-py313/bin/python scripts/prepare-net4d1b-fixture.py \
  --game build/modern-glide3-game-generation-1080-v1 \
  --binary local/resource-audit-egqtxajs/patch-files/nfs3.exe \
  --output build/net4d1b-frontend-fixture-NEW
emcmake cmake -S experiments/net4d1b -B build/net4d1b-bootstrap-NEW -G Ninja \
  -DNET4D1B_CORE="$PWD/build/web-net4b-fix-v1/libnfs_core.a" \
  -DNET4D1B_FIXTURE="$PWD/build/net4d1b-frontend-fixture-NEW"
cmake --build build/net4d1b-bootstrap-NEW -j 2

for n in 2 3 4 8; do
  node scripts/run-net4d1b-race.cjs \
    build/net4d1b-bootstrap-NEW/net4d1b_race.js \
    build/net4d1b-frontend-fixture-NEW local/web-data-glide3-five-fog-v1 \
    "local/net4d1b-N$n-NEW" "$n"
done
```

The `race` target's name identifies its Start-gate experiment, **not an executable
race simulation**. Header/image fingerprints are checked against the build.
Standalone catalog/menu probes use `scripts/run-net4d1b-bootstrap.cjs` with
`net4d1b_bootstrap.js`, the same fixture/assets, a new output directory, and
`catalog` or `menu`. Both final probes exit0; the N-VM target adds actual
network Ready/publication/Start. Available probe logs and intermediate build
directories are retained in ignored paths, never overwritten or published.

Completed checks:

* Both Node/WASM targets compile/link with warnings-as-errors; the unchanged
  Emscripten pthread+memory-growth advisory is retained.
* Final N2/3/4/8 matrix passes, including coherent names/slots/car records,
  original Client-Server topology, premature-HOST negative control, original
  callbacks, per-stream byte delivery and exact original blocking points.
* Existing NET-2H/I/J/K/L/M/R/S paired fixtures:32 scenarios pass; NET-3A automatic
  roles/early-Quit:4 more pass. Existing negative ABI/context/ownership checks
  remain in those controlled component fixtures, not fabricated N-VM state.
* 68 NET profile/generator tests pass. NET-1/NET-3 role, relay, query and NET-4A
  capacity checks pass; six NET-4A Node/WASM transport runs pass.
* 15 standalone CPU/WASM probes pass: FIFO/VM, pause input, threads/ownership,
  modern API, memory ranges/protection, video contracts, textures, fog, config,
  audio, NET-1, roles, lobby and transition. The real File worker MEMFS write
  probe passes with isolated synthetic test directories and verified output.
* A freshly compiled NET-4D1 default target retains its original N3
  join/leave/rejoin and preflight-rejection result without the bootstrap flag.
  Existing NET-4B rejoin coverage is also retained through that real native path.
* No GPU/browser test is run: no graphics source or admission behavior changes.
  Actual graphic retirement under a future N-machine handoff remains a later
  acceptance requirement.

## Changed files, preservation and next authorization

New test-only files: `experiments/net4d1b/{CMakeLists.txt,frontend.h,resources.cjs}`,
`scripts/{prepare-net4d1b-fixture.py,run-net4d1b-bootstrap.cjs,run-net4d1b-race.cjs}`,
`tests/{net4d1b_bootstrap.cpp,net4d1b_race.cpp}` and this report. The only modified
pre-existing file is `tests/net4d1_start.cpp`: explicit compile-time NET-4D1B
hooks, absent in its default target. No production function, renderer, VM
admission, relay, clock, physics, save or persistence code changes.

Hash verification preserves **114/114 protected artifacts** and **8/8 unrelated
files**. The pre-task source snapshot has848 files; only the intended test file
differs. Accepted previews, stable Glide2/Glide3 builds, NET-4A/B/C/D1 evidence,
the live relays, principal URL and saved data remain intact. No Safari, new
preview, cleanup, commit or push.

**Next step:** there is now sufficient causal evidence to authorize a
**harness-only NET-4D2 candidate for the already audited waits**, replacing fixed
two-machine/peer1 assumptions with validated native membership/peer relationships.
It must first demonstrate original queued callbacks → per-peer ACK publication
and consumption → both readiness returns for N2/3/4/8, including reversed arrival,
no contender, recursive ownership, cancellation, satisfied ACK, stale membership,
wrong peer/caller/role/argument and graphic-retirement controls. Indexed resource
phases and later lifecycle paths need their own actual coverage before production
or Safari enablement. This report neither implements nor authorizes that change.
