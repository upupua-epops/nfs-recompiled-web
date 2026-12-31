# NET-2Q — Native EA multiplayer lifecycle acceptance and checkpoint

## Accepted scope and evidence provenance

The user confirms a successful real multiplayer race in **two Safari instances**
using NET-2P: HOST and CLIENT both finish, display the original results screen
with their times and subsequently return to the main menu without blocking.
The user's review of both logs confirms that HOST completes the original
`sub_4a6a10(120,7)` teardown barrier and continues native execution.

This is functional acceptance of that tested session, not certification of
every race, track, car, setting, network condition or lifecycle branch.
Pause/resume acceptance is independently recorded in
[NET-2N](net2n-safari-continue-validation.md). Original EA messages, callbacks,
ACKs and per-client simulation remain responsible for multiplayer behavior;
the WebSocket relay transports virtual TCP data and is not an authoritative
simulation server.

The final NET-2P acceptance and successful log interpretation above come from
the user's explicit NET-2Q statement. No newly identified successful-race log
attachments or hashes were supplied with this closure request. This report
therefore does not invent new packet counts, timestamps, race settings or
simulation ratios for that successful run. Earlier reports retain their
individually examined input names/hashes and the distinction between actual
Safari evidence, static analysis, bounded fixtures and whole-barrier components.
Raw browser logs and captures are not published in this checkpoint.

Baseline: `bc0ec6e56afc4756eaa4cdd797607aed69c79cab`, branch `port-web`.
Validated preview: `nfs3-net2p-finish7-preview-20261110T231852Z`.
This closure changes documentation only; it does not modify code, broaden
admission, rebuild a replacement preview or promote the experiment to the
principal single-player URL.

## Chronology

Reports below describe the state at each increment. Their earlier “pending”
statements remain historical evidence, not a reversal of later acceptance.

| Increment | Finding or bounded change | Evidence and acceptance boundary |
| --- | --- | --- |
| [NET-2A](net2a-lobby-coherence.md) | Passive native session/player/options and UI-submission observations. | Two-Safari lobby coherence supported for identified fields; user visually confirms participants/options. Unknown option bytes and general membership/rejoin coverage remain separate. |
| [NET-2B](net2b-race-transition.md) | Start freezes in native phase1 waits while the VM is retained. | Real host/client logs and a bounded native poll/callback fixture; no forced EA state. |
| [NET-2C](net2c-phase1-admission.md) | Controlled admission at the two demonstrated phase1 pending PCs with real contention and outer ownership. | Component tests and subsequent Safari show both phase1 rendezvous complete. |
| [NET-2D](net2d-synchronizing-diagnosis.md) | Later Synchronizing stop is resource synchronization, not another phase1 failure. | Native roles identify HOST pending15 and CLIENT pending16; six unread response bytes on HOST. |
| [NET-2E](net2e-host-ack15-admission.md) | HOST-only ACK15 opportunity. | Original ACK15 is processed; later16 remains outside that policy. |
| [NET-2F](net2f-barrier16-diagnosis.md) | CLIENT has request16 but its receiver cannot acquire the VM. | Controlled callback progress demonstrated; not yet the whole bilateral exchange. |
| [NET-2G](net2g-synchronization-map.md) | Full static map:26 direct barrier callsites in12 native functions. | Two-machine conditional startup sequence is12 invocations; runtime, teardown and results waits are distinguished. Static reachability is not runtime success. |
| [NET-2H](net2h-paired-native-barriers.md) | Two isolated Node/WASM instances execute complete barriers and original EA traffic over the real adapter/relay. |20 retained16 cases plus20 twelve-invocation sequences;520 completions/callbacks. Established-session fixtures are not full game startup. |
| [NET-2I](net2i-common-barrier-admission.md) | Common policy with explicit authenticated caller scopes for12 audited startup sites. | Actual-policy paired tests pass; subsequent user logs show12/12 calls/returns and both Safari enter the race. |
| [NET-2J](net2j-escape-runtime-diagnosis.md) | Escape freeze traced to native runtime barrier8, separately from startup. | Two-Safari logs and paired native reproduction; input-observation limitations retained. |
| [NET-2K](net2k-runtime8-admission.md) | Admit only original `4c56c7`, `(30,8)`, with native cursor/coordination guards. | Safari confirms the original pause menu opens; Continue is a separate subsequent failure. |
| [NET-2L](net2l-continue-diagnosis.md) | Continue reaches native coordination9→1; HOST cannot consume ACK9. | CLIENT reply is delivered, HOST receiver waits for VM; full native paired component reproduces this dependency. |
| [NET-2M](net2m-continue-admission.md) | Four audited role-specific Continue calls, `(20,9)` then `(20,1)`. | Actual-policy9→reset→1 paired tests; original native pause clearing preserved. |
| [NET-2N](net2n-safari-continue-validation.md) | Two original bilateral Continue cycles accepted in Safari. | Original callback/ACK consumption/returns, native pause clearing and renewed world/HUD/presentation progress. Later disconnect/local-only behavior is explicitly separated. |
| [NET-2O](net2o-race-finish-diagnosis.md) | HOST freeze after finishing occurs at teardown7, before results34/35. | Original CLIENT request/callback/reply/return, HOST unread bytes and sustained depth1 VM retention; raw unread tail is not fully decoded. |
| [NET-2P](net2p-race-finish-barrier7.md) | HOST-only admission at exact `4c556e`, `(120,7)`. | Paired original ACK7, native return, input disable and critical-resource cleanup pass. User now confirms race→results→main menu at both Safari endpoints. |
| NET-2Q | Documentary closure and selected-file Git checkpoint. | No new runtime behavior or admission. Automated checks below are rerun; successful final Safari race is the user's acceptance above. |

## Production scope preserved by the checkpoint

The current experimental common policy has18 static callsites:12 startup,
one Runtime8, four role-specific Continue and one **HOST-only** finish7.
That is not18 invocations per endpoint and is not permission to admit every
barrier sharing a PC. Original resource loops can use different identifiers
at the same audited callsite; the native caller, arguments and loop index are
checked explicitly. No fabricated x86 return address is used.

Every handoff retains application/CPU/thread/FS/frame identity, appropriate
native role/arguments/session/peer/pending state, actual VM ownership,
recursive depth exactly1 and real contenders. The existing unlock retires
graphics before outer release, followed by existing FIFO readmission. Registers,
stack, native state changes, cancellation and execution order are preserved.
Results34/35 and unrelated runtime/control waits remain unauthorized.

The older phase1/ACK15 helpers and test fixtures remain as explicit historical
profiles and regression dependencies. The generator rejects combining those
per-ID policies with the common policy. Linking the helpers alone enables no
new admission; activation requires a separately generated opt-in NET profile.

The shared mutex change since NET-1 is a **nonblocking read-only admission
snapshot**, required by guarded NET handoffs and diagnostics. FIFO scheduling
itself is unchanged. Passive lobby/transition/barrier histories are bounded;
Download log uses cached host/JavaScript evidence rather than entering or
waiting for the guest VM inside the click handler.

No game executable/resource, relay protocol, physics, AI, timing, renderer,
Draw/Dispatch sampling, Fog formula, persistent-storage implementation or
single-player configuration is changed by this checkpoint. The existing five
Fog levels, Glide2/3 stable paths and native race semantics are preserved.
Multiplayer previews still use temporary MEMFS, not the user's persistent saves.

## Automated evidence and checkpoint regressions

Original component/native audits and their limitations are documented in the
linked reports. The final code is the NET-2P code; NET-2Q adds no implementation.
Fresh checkpoint runs are retained only in ignored `local/net2q-review-v1/`
and `local/net2q-net2*-pairs-v1/`.

| Check | Checkpoint evidence |
| --- | --- |
| Modern compile/link and12 focused WASM targets | Existing NET-2P build graph checked; no replacement stable artifact or new preview. |
| NET-2H and NET-2I paired startup | Each20 retained +20 sequence pairs;520 native completions and520 original callbacks each. |
| NET-2J and NET-2K paired Runtime8 | Each20 retained +20 sequence pairs;80 completions/callbacks each. |
| NET-2L and NET-2M paired Continue | Each20 retained +20 sequence pairs;160 completions/callbacks each. |
| NET-2P actual HOST-only teardown7 |20 retained +20 sequence pairs;80 completions/callbacks, original HOST ACK7 consumption and native cleanup; no CLIENT admission. |
| Profile/fixture Python checks | Exact callsites and argument/role/kind guards, native image bytes, reversible generated adaptations and no implicit activation. |
| Twelve Node/WASM probes | NET-1 guest/address/connect ABI, lobby/transition, FIFO admission, pause input, Glide3 ownership/threads, range validation, config, video and Fog. |
| Relay and launcher/storage/download contracts | Real loopback relay; isolated persistence/controller and temporary/persistent/graphics launcher plus cached download tests. No user databases accessed. |
| Native CPU draw/Fog/precision contracts | Compiled and executed against unchanged graphics contracts. |
| GPU evidence reused from NET-2P | Actual Safari isolated normal THRASH, formats, depth, alpha, Fog, lines, LFB/finish and open/close passed;29 historical sample RGBA results exactly match NET-2M. Not a new full-race pixel comparison. |

The paired checkpoint set is280 pairs /1,600 native completions and callbacks.
Each pair has separate processes/VMs and original EA exchanges over a fresh
ephemeral loopback relay. Controlled retained cases require unread original
bytes and queued receivers before admitting progress. CPU/frame preservation,
no-contender/recursive/wrong-role/wrong-context exclusions and cancellation
are checked. Synthetic fixtures establish component contracts; they do not
replace the real Safari functional acceptance or prove all game state agrees.

## Git and content audit

Preflight verified `HEAD=bc0ec6e56afc4756eaa4cdd797607aed69c79cab`, active
branch `port-web`, empty index and the actual origin fetch/push URL:
`https://github.com/upupua-epops/nfs-recompiled-web.git`. A live remote-head check agrees
with that parent; no rebase, merge or history rewrite is part of this operation.

All tracked modifications and untracked paths were inventoried, together with
ignored build/local/cache roots. The51-file explicit allowlist below contains
only NET-2 code/dependencies, tests and technical reports. Generated resources,
DLLs/executables, previews, WASM bundles, browser logs/captures, save files,
credentials and host caches are excluded. A historical report's personal
Downloads path was removed before staging; raw logs remain external.

All79 protected artifacts, including NET-2P's five files, are fingerprinted
against their existing manifests. The318 production-source fingerprints of the
validated NET-2P preview remain unchanged. The eight excluded files retain
their original fingerprints and stay untracked:

```text
docs/headless-bootstrap-experiment.md
docs/workspace-space-review.md
experiments/headless/CMakeLists.txt
experiments/headless/headless_main.cpp
experiments/headless/headless_observer.h
scripts/prepare-headless-probe.py
scripts/run-headless-probe.cjs
tests/test_headless_probe.py
```

Staging uses explicit file arguments, never `git add -A` or `git add .`.
The staged paths, file contents, whitespace, conflict markers and content scan
are checked before commit. The normal push target is explicitly
`origin HEAD:refs/heads/port-web`; the resulting remote SHA must equal the local
commit. The commit SHA and verified push outcome are reported after publication,
rather than embedding a self-referential hash in this document.

Intended commit: `feat(net): validate native EA TCP multiplayer race lifecycle`.
Only the eight declared unrelated files should remain outside the checkpoint;
the working tree is consequently not expected to be completely empty.

## Remaining boundaries

* Acceptance covers the documented two-Safari sessions, including one successful
  full race/results/menu lifecycle. It does not validate all cars, tracks,
  weather, resolutions, session options or repeated full races.
* Displaying each endpoint's times does not by itself certify every results
  row, exact cross-peer simulation determinism or all native34/35 branches.
* More than two machines, reconnect, host loss, interrupted loading, restart/
  quit variations, adverse latency/backpressure and relay deployment/security
  remain separate work. Current transport is the existing local experiment.
* No new universal timing/physics or Windows graphical-parity claim follows
  from the functional acceptance. Existing visual issues remain separate.
* Multiplayer persistence, saves, ghosts/replays and promotion to the principal
  single-player URL are not implemented or validated by this checkpoint.

## Exact checkpoint file list

The following list is the explicit staged-file manifest for this checkpoint.

```text
CMakeLists.txt
cmake/Web.cmake
docs/net1-websocket-lobby.md
docs/net2a-lobby-coherence.md
docs/net2b-race-transition.md
docs/net2c-phase1-admission.md
docs/net2d-synchronizing-diagnosis.md
docs/net2e-host-ack15-admission.md
docs/net2f-barrier16-diagnosis.md
docs/net2g-synchronization-map.md
docs/net2h-paired-native-barriers.md
docs/net2i-common-barrier-admission.md
docs/net2j-escape-runtime-diagnosis.md
docs/net2k-runtime8-admission.md
docs/net2l-continue-diagnosis.md
docs/net2m-continue-admission.md
docs/net2n-safari-continue-validation.md
docs/net2o-race-finish-diagnosis.md
docs/net2p-race-finish-barrier7.md
docs/net2q-multiplayer-validation.md
experiments/modern-glide3/game_preview.html
experiments/net1/barrier_admission.h
experiments/net1/guest.cpp
experiments/net1/guest.h
experiments/net1/lobby_audit.h
experiments/net1/transition_audit.h
experiments/net2h/CMakeLists.txt
include/lib/mutex.h
scripts/net2i_profile.py
scripts/prepare-net1-address-profile.py
scripts/prepare-net2b-transition-fixture.py
scripts/prepare-net2h-paired-fixture.py
scripts/prepare-net2j-runtime-fixture.py
scripts/prepare-net2k-runtime-fixture.py
scripts/prepare-net2l-continue-fixture.py
scripts/prepare-net2m-continue-fixture.py
scripts/prepare-net2p-finish-fixture.py
scripts/run-net2h-paired.cjs
src/lib/mutex.cpp
tests/glide3_temporary_launcher.cjs
tests/net2a_lobby.cpp
tests/net2b_transition.cpp
tests/net2h_paired.cpp
tests/test_net1_profile.py
tests/test_net2h_fixture.py
tests/test_net2i_profile.py
tests/test_net2j_fixture.py
tests/test_net2k_profile.py
tests/test_net2l_fixture.py
tests/test_net2m_profile.py
tests/test_net2p_profile.py
```
