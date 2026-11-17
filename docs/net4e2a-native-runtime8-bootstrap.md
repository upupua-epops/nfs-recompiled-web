# NET-4E2A — Native Runtime8 bootstrap in the N-VM harness

## Result and stop condition

**Runtime8 is not reached. No admission, production integration or preview is
added.** Native Start and input setup are reproducible for N=2,3,4,8, and the
original input worker can now be created legitimately. However, contiguous
Loading/world initialization remains outside this component harness. The first
whole-function attempt stops at its explicit unsupported UI boundary, `444be0`.
A second separate fixture includes that **real original implementation** and
reaches an unbound driver contract: `431a20 → [9ef96c]`, value0,
`_THRASH_setstate@8`. Both endpoints fail there before resource synchronization
and world initialization. This is more specific than the old fixture boundary.

The missing preparation is now more specific than an input-cursor threshold:

- The previous harness never created native worker `41d7e4`.
- It does not register native periodic callback `42dc60` through the world
  initialization path.
- It has **zero racing-player slots**, no world updates and no input consumer.
- Initial input setup sets the previous pause cursor to32. The first eligible
  request requires **consumed cursor >64**, not merely >32.

Calling the consumer repeatedly with zero players would increment its cursor
without consuming player input. That would manufacture progress even though the
increment instruction itself is original. It was deliberately not attempted.

This does not contradict [NET-4E1's Safari VM-retention diagnosis](net4e1-n-player-pause-audit.md),
or indicate a regression in stable N=2. It is a demonstrated limitation of this
headless component fixture. [NET-4E2](net4e2-runtime8-vm-admission.md) remains
blocked before its Runtime8 admission matrix.

## Provenance

Pinned executable: `local/resource-audit-egqtxajs/patch-files/nfs3.exe`.
SHA-256: `240a083a78ac3b836f0bdf3fe643a1c6568c12eefa5a186a2f6edd808596dca6`.

The focused audit matches **2230 instruction encodings in26 original functions**
to PE bytes and independently decodes each instruction with installed Capstone.
Native callback table entries and the six-instruction worker-creation caller
fragment are also verified. The additional original UI experiment verifies
another443 instructions in six functions, plus the native THRASH export
descriptor:32 functions and2673 encodings in total. Private evidence is retained under ignored
`local/net4e2a-review-v1`; Safari logs and binary resources are not published.

Function/line references below use the existing reference translation in
`build/modern-glide3-game-generation-1080-v1`. Generated production C++ is not
manually edited.

## Original sequence and dependencies

| Stage | Native function / instruction | Contract and dependency |
| --- | --- | --- |
| Base clock | `4b5cca..4b5ccf → 48eff0(128)`, `.28.cpp` | Original128Hz clock initialization; already executed by the harness. `48eb90` advances `79c1a4` and dispatches registered callbacks in `79c130`. This alone does not sample controls. |
| Input worker | `4b5d44..4b5d5a → 4df7a0`, entry `41d7e4`, `.4.cpp:22960` | Native thread descriptor is at `7a3aac`. The worker creates its original event (`5efdf0`), waits through `4dfb70`, and calls `48f550` when signalled. It is separate from the clock and EA receiver. |
| Start continuation | Frontend `441635 → 49acd0`, `.25.cpp:6493` | Calls whole `49bab0` first, then original31 and racing configuration copying. The harness's previous independent barrier31 fragment does not execute this whole function. |
| Resource Loading | `49bac4/bac9 → 444be0(EAX=115)`, `.25.cpp:10640` | The original Loading UI call precedes the15+i/23+i resource loops. The additional real-UI fixture proceeds into text preparation and fails at the unbound driver state callback. Neither boundary is a pending EA barrier. |
| Racing slots / scene | `4a36f3 → 474ca0`, `.21.cpp:4606` | Barrier13, catalog preparation and native race-type dispatch to `473bf0`, `474310`, `473ee0` or `474640`. Those routines derive `6fd514` and local racing slot `6fd4f4`; machine count must not be substituted for racing-player count. |
| World initialization | `4a36f8 → 4a33f0`, then `4a352b → 4c62a0` | Original resources, audio/render/world dependencies precede the active loop. In `4c62a0`, callback registration at `4c62fa` precedes later initialization and `4c6394 → 4c63c0`. These dependencies are omitted by the existing component fixture. |
| Periodic input scheduling | `42dcb0`, `.7.cpp:13720` | Registers **original** `42dc60` through `48ee30`, resets its native counters and records registration in `5537a4`. It must not be inserted after setup as an arbitrary clock-reset workaround. |
| Periodic callback | `42dc60`, `.7.cpp:13651` | Every clock dispatch increments `5efdf4`; every second increments `5efdf8`; every fourth increments `5efdfc` and signals the input worker. Relative to nominal128Hz this yields64/32Hz counters and32Hz sampling. These are code-derived nominal rates, not a measurement of every host timer interval. |
| Control sampling | `41d801 → 48f550`, `.23.cpp:20981` | Reads original mappings/device state and invokes original callbacks from `554e34`; writes native control samples at `79c338`, updates `79c4ac`, calls `48fa10`. No sample is supplied by this harness. |
| Input setup | `4c63c0`, `4c63f0`, `.30.cpp:33439/33498` | Creates original synchronization objects, pauses production, executes5/6, initializes128-slot rings with four resident entries, sets consumed cursor0, credit3, and finally clears `560108`. Setup does not consume those entries. |
| Producer / EA tag6 | `48fa10 → 4c60c0`, `.30.cpp:32467` | Respects mode and `560108`; uses the original local racing slot. HOST stores local input and assembles the original input message; CLIENT sends its original input message to HOST. Original table `55ecbc[6]` points to `4c61e0`, which routes received input into `4c6530`/`4c66a0`. |
| Availability / credit | `4c6530`, `4c66a0`, `4c6ae0` | Native ring availability, per-player positions, credit and bounded lead are authoritative. Advancing one cursor cannot substitute for these contracts. |
| Active world loop | `4a37de → 4c63f0`, `4a37e3 → 4c4e40`, `.30.cpp:27286` | Whole loop couples pending updates to native input credit. Before simulation it processes pause coordination; on even `7d36b0` calls `4c67a0(EAX=7d36b0>>1)` at `4c52f1`. |
| Consumer | `4c67a0`, `.30.cpp:34562` | Reads each of `6fd514` real player slots into the current input array, clears consumed ring flags and increments `7d5714` at `4c682d`. With count0 its loops are empty but it still increments the cursor. |
| World update | `4c5358/4c53e1 → 4c48d0`, `.30.cpp:25859` | Updates original world/entities and advances `7d3684`. This requires initialized resources and entities; it is not a safe isolated counter pump. |
| Pause trigger | `4c4de0`, `.30.cpp:27126` | Uses world-transition state, countdown/world counter and original action-edge reader `48f7b0(1,1)` when requested. In the ordinary submode0/1 path, world counter32..319 rejects pause; >=320 permits it. This is distinct from the input-cursor cooldown. |
| Coordination | `4c55a0`, `.30.cpp:29287` | Original EA tag8/subtype0 establishes a target through `4c5b00`; target is HOST producer+2 via `4c6970`. Input must subsequently reach that target. |
| Runtime8 | `4c56a9..4c56c7 → 4a6a10(30,8)` | ECX is the input target, not a participant index. Original HOST/CLIENT waits are `4a6ab0`/`4a6b87`; original type4 callback is `4a6c40`. No new admission was added. |
| Pause activation | `4c56cc..4c56ef`, then `4c4de0 → 4c4d80` | Post-barrier callback pumping must finish, then original `4c4dbe` sets pause. Neither a standalone barrier return nor a fabricated pause flag validates this sequence. |

EA input tag6, coordination tag8/subtype0 and EA type4/barrier8 are distinct
contracts. No new request, ACK, packet, key event or control sample is constructed.

### Exact cooldown

`4c5540` clears coordination fields and writes32 to`7d36cc` at`4c5553`.
`4c63f0` calls it at`4c64ac`. Later:

```text
4c55f2  EDX = [7d36cc]
4c55f8  EDX += 32
4c55fb  EAX = original consumed cursor (4c69a0)
4c5600  CMP EDX,EAX
4c5602  signed JGE -> no new request
```

Thus the initial cursor must be at least65. This corrects any interpretation of
the earlier shorthand “threshold32” as an absolute initial cursor requirement.
Passing this comparison alone still does not establish target arrival, Runtime8,
or a valid world/UI pause.

## Harness implementation and measured boundary

Only separate harness files are added:

- `scripts/prepare-net4e2a-fixture.py`: derives a separate fixture from NET-4E2,
  adds original dependency seeds and PE-derived input callback targets, copies
  exactly `4b5d44..4b5d5f` (exclusive) for native input-worker creation. Original
  EAX/EDX/EBX/ECX and stack descriptor argument are retained. The wrapper checks
  ESP restoration and restores its caller CPU as in the existing component API.
  Optional `--include-loading-ui` adds original `444be0` and its available
  dependency closure in another fixture, without substituting its behavior.
- `experiments/net4e2a/CMakeLists.txt`, `tests/net4e2a_loading.cpp`: isolated
  Node/WASM executable, existing unchanged core and VM/admission/transport code.
- `experiments/net4e2a/observer.h`: harness-only counters and VM-owned snapshots;
  no native-memory writes or production instrumentation.
- `scripts/run-net4e2a-bootstrap.cjs`: reuses the original N-VM driver, adds
  preparation controls and explicitly rejects Runtime8 acceptance if unreachable.
- `tests/test_net4e2a_bootstrap.py`: provenance, negative matrix, original Loading
  boundary and pre-existing-file preservation checks.

Native worker creation uses an explicitly partial, byte-verified original caller
fragment, **not** execution of the whole application bootstrap `4b5c00`. It is
not claimed as a complete dependency closure of the game startup. The observer
records only seven aggregate PC counters and a few command-time samples per
endpoint; it introduces no per-draw tracing, sleeps or native clock changes.
Controller delays occur while the command VM is released and are observation
intervals, not a guest pacing mechanism.

### Controls and matrix

The `none` control retains original setup without worker or periodic callback.
In N=2 its real clock advances, while no input sample/consumer/Runtime8 executes.
The `worker` control creates the original thread, but does not register the
world's periodic callback out of order. The original event remains unsignalled.

| N | Original Start | Input5/6 calls / returns per endpoint | Worker entries | Racing players | Producer / consumer | Runtime8 / ACK8 | Outcome |
| --- | --- | --- | --- | ---: | --- | --- | --- |
|2|Both complete|1/1 for each ID|1 each|0 each|4/0 each|0 /0|Missing preparation reproduced|
|3|All complete|1/1 for each ID|1 each|0 each|4/0 each|0 /0|Missing preparation reproduced|
|4|All complete|1/1 for each ID|1 each|0 each|4/0 each|0 /0|Missing preparation reproduced|
|8|All complete|1/1 for each ID|1 each|0 each|4/0 each|0 /0|Missing preparation reproduced|

For each5/6 phase the HOST publishes/consumes each peer's original ACK once;
each CLIENT consumes the original request and replies once. The inherited driver
checks these values; no missing ACK is bypassed. The matrix executes one
request-first order per N. It is **not** a Runtime8 arrival-order test or a
positive Runtime8 completion matrix.

Final evidence: `local/net4e2a-review-v1/final-matrix.json` and the four
`final-worker-no-callback-N*/result.json` files. Each endpoint has:

```text
TCP mode=4; input worker handle !=0; native event handle !=0
native 128Hz clock progresses between samples
registered periodic callback=0; sample count=0
producer=4; consumer=0; previousPauseCursor=32
racingPlayerCount=0; worldCounter=0
coordination pending=0; target=0
VM-owned sample: recursive depth1
PC counters: [41d7e4=1, 48f550=0, 48fa10=0,
              4c65f3=0, 4c6797=0, 4c682d=0, 4c56c7=0]
```

These are command-time ownership samples, not measurements of long VM holds or
proof of fairness under a pending Runtime8 callback. The cached raw field
`flag7d3698` is a transition/control flag, **not** a boolean proof of active race.
An earlier exploratory executable labelled that field `worldActive`; that label
was corrected before the final runs. Lack of world execution is instead shown
by zero player slots/world updates and the unreachable original continuation.

The existing direct whole `4c55a0(EAX=1)` component call returns0. That argument
is only a component API trigger, not a synthetic SDL key or a claim to have driven
the real Escape/action-edge path. It emits no coordination request in these
states. All Runtime8 request/publication/reply/return counters remain zero.

### Whole original continuation attempt

After authentic Create/Join/Ready/Start in N=2, command22 invokes whole
`49acd0`, matching the original frontend continuation at`441635`.
Both private VM logs record:

```text
NET4D1-UNAVAILABLE pc=0x444be0 eax=0x115 edx=0x0 ebx=0x0
RuntimeError: Aborted(native code called abort())
... net2h::Methods::sub_49acd0 ...
```

`49acdb → 49bab0 → 49bac9 → 444be0` explains the boundary against the PE.
The first fixture intentionally aborts at this unprovided UI helper; it does **not**
return success. This is an explicit fixture limitation, not a native game crash,
network timeout, EA rejection or newly demonstrated VM-retention deadlock.
No resource barrier in this whole continuation, scene initialization or world
loop is reached. Raw evidence is retained in
`final-whole-loading-N2/N4D5B0.log` and`N4D5B1.log`; the driver exits1 and stops.
The successful independent input components must not be mistaken for contiguous
Loading coverage.

### Additional original-UI experiment: actual next dependency

The artificial fixture boundary was not treated as an engine limitation. A
second isolated fixture was generated with `--include-loading-ui`, compiled and
run in N=2. It includes whole original `444be0`, `444a80` and their available
dependencies. No success-return replacement is used. Both endpoints execute:

```text
49acd0 -> 49bab0 -> 444be0 -> 444a80 -> 443a90
       -> 452020 -> 4da4a0 -> 431900 -> [9ef96c] = 0
[guest-call] Unregistered target=0x00000000 ip=0x00000000
```

The final indirect CALL is original `431a20`. The text routine at `4da4de`
invokes original state selection with EAX1 and EDX read from`8b7624`.
`431900` checks/caches that state, then calls the **unbound** function pointer.
The observed missing-call registers include ECX1/EBX1 and EAX0/EDX0, consistent
with the original state1 branch. The native eight-byte export descriptor at
`4f8450` is `a8d554006cf99e00`: string pointer`54d5a8` resolves to
`_THRASH_setstate@8`, destination slot`9ef96c`.

This identifies the exact missing initialization contract: the network-only
fixture has not installed/initialized the real graphics driver and its API
table. Its initialization (`net2h::installNative`, `net1::install`, native CRT,
frontend asset parsing and network setup) is not the integrated Glide3 game
startup in `experiments/modern-glide3/game_preview.cpp`. Merely including more
UI instructions cannot bind a driver. This is **not** evidence that Node, WASM
or Safari cannot support Runtime8, nor proof that a WebGL capability is absent.
No graphics context has been opened by this harness. No callback pointer or
successful THRASH return is invented to continue.

The stack and missing-call error are retained separately in
`native-ui-whole-loading-N2/N4D5B0.log` and `N4D5B1.log`; both fail before the
resource barriers/world. The additional fixture contains982 original methods
with986 registered entries. This is the final diagnostic boundary; no further
backend/driver integration is attempted in NET-4E2A.

## Reproduction and validation scope

Use the existing SDK, private cache/ports, and no installed dependencies:

```sh
PYTHONDONTWRITEBYTECODE=1 local/modern-tools-py313/bin/python \
  scripts/prepare-net4e2a-fixture.py \
  --game build/modern-glide3-game-generation-1080-v1 \
  --binary local/resource-audit-egqtxajs/patch-files/nfs3.exe \
  --output build/net4e2a-fixture-final-v1
emcmake cmake -S experiments/net4e2a -B build/net4e2a-harness-final-v1 -G Ninja \
  -DNET4E2A_CORE="$PWD/build/web-net4d5b-v1/libnfs_core.a" \
  -DNET4E2A_FIXTURE="$PWD/build/net4e2a-fixture-final-v1"
cmake --build build/net4e2a-harness-final-v1 -j 2
NET4E2A_BOOTSTRAP=worker node scripts/run-net4e2a-bootstrap.cjs \
  build/net4e2a-harness-final-v1/net4e2a_loading.js \
  build/net4e2a-fixture-final-v1 local/web-data-glide3-five-fog-v1 \
  local/net4e2a-review-v1/new-run 2 C 1 runtime request-first
```

Use a new output directory. Replace N with3/4/8 for negative matrix rows.
Variant`none` omits worker creation. Variant`loading` attempts the whole original
continuation. In the first fixture it stops at`444be0`; adding
`--include-loading-ui` during generation of a separate fixture and compiling
that fixture reaches the unbound THRASH slot instead. The additional artifacts
are `build/net4e2a-fixture-native-ui-v1` and
`build/net4e2a-harness-native-ui-v1`; the runner takes those paths explicitly.
Exit2 means the coverage gate is closed;
exit1 in the documented Loading tests retains the actual unsupported boundary.
Neither is Runtime8 success.

Final fixture generation compiles/links978 original methods with983 registered
entries. Six audit/regression checks cover the original encodings/callsite,
worker fragment, four negative matrix rows, explicit whole-Loading abort and
the additional original-UI/unbound-driver failure, and preservation of all
pre-existing sources. Historical generation/compiler errors
(a missing observed method seed and an accessor type declaration) occurred only
in new harness files and were corrected before final runs; their ignored build
outputs remain retained. No intermittent Ready failure was observed in these
completed runs. No production/GPU behavior changed; no GPU or Safari execution
is claimed or required to classify this harness boundary.

The existing three NET-4E2 audit checks also pass. Fingerprint verification finds
zero changes in924 pre-existing non-ignored files, all114 protected artifacts,
the eight unrelated files and the five NET-4D5B served preview artifacts;
additional NET-4D3/NET-4D4B preview checks also pass. Python/Node syntax checks
and `git diff --check` pass. Branch remains `port-web` at `2aebc32` with previous
pending work preserved; only the new NET-4E2A harness/test/report files are added
by this task. No staging or Git publication operation is performed.

## Conditions for resuming NET-4E2

The next prerequisite is to supply the **real graphics driver/module/API-table
initialization needed by original Loading UI**, and subsequent native
resource/scene/world dependencies, in a suitable harness. The demonstrated
missing contract is `_THRASH_setstate@8`, not an EA ACK or a reason to change
admission. Preserve the existing real driver path; do not bind a success-return
double. The worker helper is reusable, but is not sufficient. Preserve
the original order: resource/session configuration, racing-slot initialization,
world/resource setup, periodic callback registration, synchronization setup and
the active producer/consumer loop. Exercise the real pause caller/action path
only after that preparation is valid.

Positive acceptance still requires original samples and native consumption,
cursor eligibility, tag8 target coordination, subsequent arrival at the target,
authenticated `4c56c7`, real original request/ACK flow, and post-barrier progress.
Do not unblock the test by calling `4c67a0` with zero slots, assigning player
count/local slot, manually signalling events, injecting a control packet,
advancing clocks or registering callbacks out of order.

No further Safari recording is requested: current evidence identifies a local
harness dependency. Runtime8 N>2 admission, pending-callback handoff tests and
positive pause activation remain unvalidated. All existing policies, stable N=2,
FIFO, renderer, physics, clocks, protocol, saves,114 protected artifacts and eight
unrelated files are preserved. No preview, cleanup, commit or push is performed.
