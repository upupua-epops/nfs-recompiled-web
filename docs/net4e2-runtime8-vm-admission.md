# NET-4E2 — Runtime8 admission: harness prerequisite not satisfied

## Decision

**Stopped before admission implementation and experimental integration. No
preview was generated.** The native callsite and the Safari VM-retention diagnosis
remain confirmed. However, the existing N-VM component harness does not yet
reach Runtime8 through native input progression. Its successful input setup is
not a successful Runtime8 test. The requested gate requires both original barrier
completion and native pause activation; neither is demonstrated by this harness.

This is a harness coverage limitation, not a newly discovered failure of the
stable two-player pause or evidence against the NET-4E1 Safari diagnosis.
Continue9/1 and all production admission policies remain unchanged.

References: [NET-4E1](net4e1-n-player-pause-audit.md),
[NET-4D5B](net4d5b-loading-vm-admission.md),
[NET-2K](net2k-runtime8-admission.md),
[NET-2M](net2m-continue-admission.md).

## Native audit

Pinned Modern executable:
`local/resource-audit-egqtxajs/patch-files/nfs3.exe`, SHA-256
`240a083a78ac3b836f0bdf3fe643a1c6568c12eefa5a186a2f6edd808596dca6`.
315 instruction encodings in six focused original functions were matched to PE
bytes and individually decoded with installed Capstone. Evidence is retained in
ignored `local/net4e2-review-v1/native-audit.json`.

Line references below are in the reference translation
`build/modern-glide3-game-generation-1080-v1` and are not edited generated code.

| Native path | Verified contract |
| --- | --- |
| `sub_4c55a0`, `nfs3hp.30.cpp` | Rejects main modes 0/1 and submode >1. An initial trigger also requires no outstanding target/request and consumed input cursor greater than previous coordination cursor +32. |
| `4c56a9`, `4c56ae`, `4c56c7` | Original `MOV EDX,8`, `MOV EAX,30`, relative CALL to `4a6a10`; ECX is the native input target, not a machine index. |
| `4c56b3..4c56c1` | Publishes the coordination target to `7d36cc` and enables `560108` before the call. The existing stable guard also checks `7d36c0`, `7d36c8`, the saved target and consumed cursor. |
| HOST `4a6ab0` / CLIENT `4a6b87` | Actual pending barrier instructions. HOST waits per peer ESI; CLIENT waits for request publication. Native callbacks may need VM readmission after entering a critical section. |
| `4c56cc..4c56ef` | Original post-barrier work and callback-pump wait precede the coordination success return. A barrier return alone is insufficient. |
| `sub_4c4d80`, `.30.cpp:27027` | Native pause activation writes `7d36a0` at `4c4dbe` and continues through real UI/input helpers. Calling a barrier directly cannot validate this path. |
| `sub_4c6970` | Derives the HOST coordination target from the original producer cursor +2. |
| `sub_4c67a0`, `.30.cpp:34562` | Consumes native ring data and advances `7d5714` at `4c682d`; not a license for the harness to write or arbitrarily advance this cursor. |

`experiments/net1/barrier_admission.h:149` preserves its exact-two restriction
and its HOST peer-1 limitation. `experiments/net4d5b/admission.h` still authorizes
only the ten Loading callsites and delegates runtime calls unchanged. No
condition was widened.

## Harness-only preparation added

NET-4E1 prepared native Create/Join/Ready and input setup, but left
`6fd3b0=0`. Its whole `4c55a0(1)` invocation therefore returned before coordination.

The separate NET-4E2 fixture now provides command18:

1. Parse the original `connect.mnu` via whole `449510`, using the existing PE
   string at `537d1c`.
2. Locate the original TCP descriptor through `442a40(6040d0,537904)`.
3. Invoke whole original selection callback `440730` with that real descriptor.
   Its original store at `4407dc` selects mode4.
4. Parse original `mainmult.mnu` again and resolve its real Ready widget.

This invokes the real callback directly; it is **not** a physical keyboard test
or a claim to execute the complete frontend navigation loop. No fake widget,
mode assignment, input ring, protocol record, ACK or pause flag is constructed.
The harness command wrapper checks restored ESP and restores the caller CPU as
in the existing component harness. The added seed is reproduced from the pinned
translation, rather than manually changing generated C++.

Files added, all harness/documentation only:

- `scripts/prepare-net4e2-fixture.py`: separate fixture, original TCP callback seed
  and preparation command; existing generator/admissions are untouched.
- `experiments/net4e2/CMakeLists.txt`, `tests/net4e2_loading.cpp`: isolated WASM
  executable linking the existing core with the existing VM/transport harness.
- `scripts/run-net4e2-pause.cjs`: reuses the NET-4E1 driver with explicit TCP
  preparation and a closed Runtime8/native-pause coverage gate.
- `tests/test_net4e2_runtime8.py`: PE provenance, explicit non-acceptance and
  preservation checks.
- This report.

## Observed execution and acceptance result

Two independent N=2 preparation runs used private Node/WASM instances, an
ephemeral loopback relay and staged native resources, with no IndexedDB or
Safari. HOST and CLIENT completed original Create/Join/Ready/Start, followed by
the original input setup barriers 5/6. TCP selection yielded descriptor6311648,
mode4 at each endpoint.

The decisive run is
`local/net4e2-review-v1/n2-coverage-gate/result.json`:

| Measure | HOST | CLIENT |
| --- | ---: | ---: |
| Whole input5 calls / returns | 1 /1 | 1 /1 |
| Whole input6 calls / returns | 1 /1 | 1 /1 |
| Original ACK publication / consumption per phase | 1 /1 | Original request consumption and reply once |
| Main mode / submode | 4 /0 | 4 /0 |
| Consumed / producer cursors | 0 /4 | 0 /4 |
| Coordination pending / target | 0 /0 | 0 /0 |
| Whole `4c55a0(1)` result | 0 | 0 |
| Runtime8 calls / returns / callbacks | 0 /0 /0 | 0 /0 /0 |
| Native pause flag | 0 | 0 |
| Timeout / inactive / cancellation branches | 0 /0 /0 | 0 /0 /0 |

The improved fixture passes the mode guard but does not pass the original
32-cursor pause-coordination cooldown. Input setup prefills four entries;
it does not execute an active world/input producer-consumer loop. The authentic
zero result is retained. No target or cursor is fabricated to get past it.

The coverage gate reports `preparationPassed=true`, `runtime8Acceptance=false`,
`pass=false`, exits2 and retains the evidence. The first preparation run's
inherited `pass=true` only described setup/input-component checks; **it must not
be cited as Runtime8 acceptance**. The separate gate removes that ambiguity.
An earlier command-line typo supplied `C` instead of N and was rejected by
argument validation before any relay or VM started; it is not a runtime result.

### Required matrix status

| N | Preparation | Runtime8 old-policy stall | Candidate completion / unique ACKs / native pause | Decision |
| --- | --- | --- | --- | --- |
|2|TCP mode4 and input5/6 demonstrated|Not reached|Not reached|Coverage gate rejects acceptance|
|3|Existing NET-4E1 mode0 preparation is not sufficient|Safari stall established in NET-4E1; not reproduced by the improved harness|Not run|Stopped at prerequisite|
|4|Existing NET-4E1 mode0 preparation is not sufficient|Not reproduced|Not run|Stopped at prerequisite|
|8|Existing NET-4E1 mode0 preparation is not sufficient|Not reproduced|Not run|Stopped at prerequisite|

No candidate policy was implemented, so altered-arrival, in-flight callback,
ownership/depth/cancellation and wrong-context negative controls of that
candidate are **pending**, not passing. The successful preparation is not a
substitute for them. Full CPU/GPU/ABI/FIFO/storage/launcher regression stages and
preview publication were not entered after the failed coverage prerequisite.
The three read-only audit checks pass; those checks verify the limitation, not
the requested Runtime8 functionality.

## Reproduction

Use the existing SDK and private EM_CACHE/EM_PORTS, without installing tools:

```sh
PYTHONDONTWRITEBYTECODE=1 local/modern-tools-py313/bin/python \
  scripts/prepare-net4e2-fixture.py \
  --game build/modern-glide3-game-generation-1080-v1 \
  --binary local/resource-audit-egqtxajs/patch-files/nfs3.exe \
  --output build/net4e2-fixture-v1
emcmake cmake -S experiments/net4e2 -B build/net4e2-harness-v1 -G Ninja \
  -DNET4E2_CORE="$PWD/build/web-net4d5b-v1/libnfs_core.a" \
  -DNET4E2_FIXTURE="$PWD/build/net4e2-fixture-v1"
cmake --build build/net4e2-harness-v1 -j 2
node scripts/run-net4e2-pause.cjs \
  build/net4e2-harness-v1/net4e2_loading.js build/net4e2-fixture-v1 \
  local/web-data-glide3-five-fog-v1 local/net4e2-review-v1/new-run \
  2 C 1 runtime request-first
```

The output directory must be new. The final command is expected to exit2 until
native Runtime8 and pause activation are genuinely covered. The Node driver
terminates only the private test processes it owns and retains their evidence.

## Preservation and next boundary

All918 pre-existing non-ignored file fingerprints are unchanged, including
production files with pending changes from earlier NET-4 work. The114 protected
artifacts, eight unrelated files and additional NET-4D3/NET-4D4B/D5B preview
artifacts were checked separately. No stable preview, saves, persistence,
relay8004 configuration, FIFO or renderer was modified. No Safari execution,
cleanup, commit or push took place.

**Next necessary increment is harness bootstrap, not production admission:**
reach a native active-world input producer/consumer path that advances beyond
the original coordination cooldown, then drive the real pause caller through
`4c55a0`, Runtime8 and `4c4d80`. The current component fixture deliberately omits
contiguous graphical Loading/world initialization; the previously documented
whole-Loading boundary is original UI helper `444be0`. Solving it must not use a
successful dummy UI return, manual input cursor writes or fake pause flags.

Only after that prerequisite can a candidate Runtime8-only scope authenticate
`4c56c7`, `(30,8)`, the live input target, native role/membership/session, pending
peer/request, current VM ownership, depth1 and real contenders, with existing
graphics retirement and FIFO readmission. It must delegate N=2 unchanged and
must reject Continue9/1 and all other callsites. This is the proposed boundary,
not an integrated or validated policy. No further Safari reproduction is
requested to compensate for this harness limitation.
