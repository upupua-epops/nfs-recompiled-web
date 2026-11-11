# NET-1: original TCP lobby over a virtual WebSocket transport

Current status (2026-11-04): **NET-1 lobby milestone manually validated in two
real Safari instances**, using
`nfs3-net1-join-admission-preview-20261104T120456Z`.
The host accepts the client's virtual TCP connection; both directions deliver
and consume matching byte streams. Original EA callbacks execute, the client's
native version check succeeds, and `sub_49e800` returns 1. The user confirms
lobby access. Both endpoints report two machines; this does not establish full
participant identity, option agreement or ready/start synchronization.
**No multiplayer race has been tested.**

The NET-1-only join admission boundary is now validated by the real Safari path,
in addition to its coordinated Node/WASM reproduction. Shared FIFO admission,
graphics, physics, timing and saves remain unchanged. Earlier sections below
retain the chronological investigation, including superseded Connecting/queued
byte observations and pending acceptance instructions. The final milestone
section records the current evidence and its limits.

## Preserved baseline and scope

Branch: `port-web`; preserved pre-NET-1 baseline:
`ead2feae9ed5b905ab8f17b8274fffd7dc35ef02`.
Origin: `https://github.com/upupua-epops/nfs3-web.git`.
No branch switch, reset or cleanup was used for this investigation. The user has
authorized one NET-1-only checkpoint; unrelated headless/space-review work is
outside its scope.

`NFS_NET1` defaults OFF and requires the separate Glide3 preview. Enabling
persistent storage with NET-1 is a configuration error. The experiment uses
private per-document MEMFS, never mounts either user IDBFS namespace, and does
not import saves. The existing main URL and all stable artifacts are preserved.
The headless experiment remains unchanged and paused.

The relay forwards opaque ordered bytes. It does not execute physics, parse EA
packets, replace the native protocol, change compatibility checks or act as an
authoritative simulation server. Scheduler, FIFO admission, renderers, fog,
resolutions, native controls and race logic were not modified.

## Confirmed cause of the apparent IPX crash

Evidence is retained in `local/net1-safari-startup-v3/`, particularly
`host-net-screen.log`, `host-final.log` and `client-final.log`, for build
`nfs3-net1-glide3-preview-20261103T023424Z`.

The original translated instruction stream explains the order:

1. `sub_49f150`, at `0x49f18d`, calls the IPX initializer `sub_4f63d0`.
2. `sub_4f5c10` opens `socket(AF_IPX=6, SOCK_DGRAM=2, protocol=1000)` at
   `0x4f5cb2`. NET-1 rejects it with `WSAEAFNOSUPPORT` (10047).
3. Its invalid-socket path (`0x4f5cf3` -> `0x4f5e20`) handles that failure.
4. Enumeration subsequently calls the TCP initializer `sub_4f7830` at
   `0x49f19c`; this is not proof of an incorrect user protocol selection.
5. `sub_4f7830` pushes `63` at `0x4f7850`, calls the imported
   `GetSystemMetrics` at `0x4f7852`, and tests bit zero at `0x4f7859`.
6. Shared `src/lib/winapi/user32.cpp::GetSystemMetrics` supports only indices
   0/1. Index 63 reaches its fatal assertion (line 352 in this checkout).

The symbol file belonging to that served build resolves the trap through
`GetSystemMetrics`' stdcall wrapper -> `sub_4f7830` -> `sub_49f150` ->
`sub_49e360` -> `sub_4405ba` -> `sub_44ab40` -> `sub_44b230` ->
`sub_4730d0` -> `sub_4a3db0` -> `sub_524290` -> `sub_5158a0` ->
`sub_4f7fa0` -> preview entry/`runThread`. Later `emscripten_proxy_async`
errors follow the terminated worker and do not identify the first failure.

The source of this evidence is generated output, read only, under
`build/modern-glide3-game-generation-1080-v1/nfs3hp.26.cpp` and
`nfs3hp.42.cpp`, including original addresses and instruction bytes. No generated
C++ was edited. The import registration pins `GetSystemMetrics` to `0x400ab5`.

[Win32 documents SM_NETWORK=63](https://learn.microsoft.com/en-us/windows/win32/api/winuser/nf-winuser-getsystemmetrics)
as a low-bit network-presence query, with other bits reserved. NET-1 now adapts
only this metric: its virtual TCP provider is available when the browser
supplies WebSocket support. This is **not** a claim of relay reachability or
successful connection: `WSAStartup` still waits for a real relay Ready message
and fails on timeout/error. All other metrics delegate to the original wrapper.
The shared Win32 implementation remains unchanged. IPX remains unsupported;
no IPX call is made to succeed artificially.

The isolated stdcall test verifies index 63 and delegation of indices 0/1,
return value, stack cleanup and register preservation. This fixes the confirmed
missing contract. A subsequent NET-1B Safari session reached and passed the
query on both instances (host 13:07:34, client 13:13:44 UTC), in build 121921Z.
Evidence: `local/net1b-safari-v1/`. IPX was still rejected; TCP was selected
explicitly through the original UI.

## Native TCP and version contracts

The Modern selector uses transport kind 2 for TCP. `sub_49ea70` tests
`[0x55e71c] == 2`, parses the supplied address through `sub_4a2f50` and calls
the address converter through `sub_4f5050`. This produces an endpoint, not a
connection; the later `sub_49e800` attempts the join. Related selection routines are `sub_49e9d0` and
`sub_49e5f0`; they were inspected, not replaced. `sub_43fd10` supplies the native
default port 9803 via `[0x6fd1dc]`. The relay preserves virtual addresses and
ports; it does not force the native selector or reinterpret EA packets.

The native compatibility consumer at `0x4a6ced` loads the real string at
`0x55e898`: **`27, 2.0`**. Its binary bytes are checked by the profile test and
observed in Safari. This is distinct from PE FileVersion `2016.10.28.0301`.
The pinned Modern executable imports no `version.dll` functions, so
`src/lib/winapi/version.cpp` was not changed. Observing this string is not a
successful peer-version negotiation.

## Implementation and provenance

The Android reference is `ZloiKILLER/nfs3recompiled-android`, examined commit
`4a65cd49bf4af0904503fc65322d33ddc603102b`. The user's permission permits
necessary reuse; no Android implementation was copied in this increment.
Its native TCP/queue observations were checked against our Modern executable;
retail address patches and Linux socket behavior were not transplanted.
There are no new third-party dependencies. Relay, framing and adapters here
are newly authored; no permission for unrelated third-party code is inferred.

| Files | Responsibility |
|---|---|
| `experiments/net1/stream.h` | Bounded virtual stream state, readiness, partial reads, peek, credit backpressure, FIN/EOF/reset and monotonic connection IDs. |
| `experiments/net1/relay.cjs` | Loopback RFC6455 relay, two roles, virtual listeners/connections, opaque byte forwarding, credit enforcement and disconnect propagation. |
| `experiments/net1/guest.h`, `guest.cpp` | Pinned Winsock stdcall imports, validated guest memory, virtual socket resources, WebSocket callbacks, bounded native diagnostics and NET-1-only SM_NETWORK adaptation. |
| `CMakeLists.txt`, `cmake/Web.cmake` | Opt-in target, WebSocket link, storage exclusion and experimental launcher notice. |
| `experiments/modern-glide3/game_preview.cpp`, `game_preview.html` | Compile-gated adapter installation and profile notice; no graphical behavior change. |
| `scripts/stage-glide3-game-preview.py` | Separate immutable preview, input/source/artifact hashes and NET-1 metadata. |
| `scripts/check-net1-startup.py` | Two-document Safari startup capture, creates a new evidence directory; does not navigate game menus. |
| `scripts/prepare-net1-address-profile.py` | Fingerprinted NET-1-only callsite ABI adapter, derived into a new ignored directory; optional bounded read-only callback checkpoints. |
| `scripts/prepare-net1-address-fixture.py`, `tests/net1_address.cpp` | Original/adapted native address instructions and actual PE IAT; reproduces the bad stack cleanup and verifies the repaired endpoint and preserved registers. |
| `scripts/prepare-net1-address-trace.py` | Earlier isolated, read-only address trace used to locate the first ABI failure. |
| `tests/net1_stream.cpp`, `net1_relay.cjs`, `net1_guest.cpp`, `test_net1_profile.py` | Transport, relay, ABI/FIFO/memory and pinned-profile checks. |
| `tests/net1_connect.cpp` | Bound-connect ABI, original EA state callback, native join-retention reproduction and admission guarantees. |
| `docs/net1-websocket-lobby.md` | NET-1 status, reproduction, evidence and limitations. |

Existing uncommitted headless files are separate work and remain preserved:
`experiments/headless/`, `docs/headless-bootstrap-experiment.md`,
`scripts/prepare-headless-probe.py`, `scripts/run-headless-probe.cjs`,
`tests/test_headless_probe.py`. The separate `docs/workspace-space-review.md`
also remains outside NET-1. None is a dependency of this experiment.

## Transport, memory and thread behavior

The relay binds `127.0.0.1:8002/net1`, accepts the explicit
`http://127.0.0.1:8001` Origin, and permits host/client roles only. Virtual
addresses are `10.0.0.1` and `10.0.0.2`. This is a local experiment, not an
Internet service, authentication scheme or public-room implementation.

Six little-endian uint32 header fields frame each transport message. A Data
message is not an EA packet boundary. Streams have 16 KiB chunks and 64 KiB
credit windows. Reads can split or combine messages. FIN preserves queued bytes
and reverse-direction traffic; reset is distinct from clean EOF. Connection IDs
are not immediately reused. The relay bounds message size, streams and credits.

Twenty-five imports at `0x400a83..0x400a9b` retain the verified constructor
order, including WSACleanup/closesocket/socket/WSAStartup. Implemented uses cover
AF_INET/TCP sockets, virtual bind/listen/accept/connect, partial send/recv,
MSG_PEEK, select/FD readiness, FIONBIO, endpoint/address helpers, last-error,
shutdown-send and closure, including a bound nonblocking connection with a
real virtual source endpoint. Unsupported families, UDP/IPX, socket options
and other unsupported shutdown modes return explicit Winsock errors. This is
not a complete Winsock implementation; a new reached contract may still block
the real lobby.

Outgoing data is copied before an asynchronous send. Incoming data is owned by
the stream and copied only after revalidating the guest destination. No guest
pointer survives a wait. Blocking network waits release the execution context
through the existing pre-unlock hook and reacquire it through FIFO admission.
Main-runtime WebSocket callbacks update transport state, not guest memory.
No additional sleeps, pacing changes or race-clock modifications were added.
Address-helper scratch storage is experimental and not a demonstrated complete
thread-local Winsock hostent/inet_ntoa implementation for future consumers.

## Tests and observed execution

Existing results were reused rather than rebuilding the stable clients or
rerunning whole suites without a changed dependency.

| Check | Result and scope |
|---|---|
| NET-1 Release generation inputs, compile and link | `build/web-net1-v1/nfs3hp.html` and `web_net1_guest_test.js` linked; latest log `local/net1-build-v1.log`. Emscripten warns about a large preload bundle and pthread memory growth; these are not lobby validation. |
| Native C++ stream test | Passed partial/peek/order, full credit window/backpressure, FIN/reverse traffic/EOF, errors, IDs and explicit condition-variable wakeup. |
| Node relay test | Passed real WebSocket fragmentation, ordered streams, credits, distinct connections, half-close/reset and refusal/reconnect cases. Synthetic clients, not EA handshake. |
| Node/WASM guest ABI test | `local/net1-guest-test.log`: PASS. Real stdcall dispatch, stack/register preservation, invalid families/ranges, nonblocking readiness, partial/peek, endpoint ports, closure; coordinated blocking recv/listen uses the actual FIFO VM and an event thread. Transport events are controlled doubles. Includes SM_NETWORK and original 0/1 delegation. |
| Pinned Python profile | Five checks pass: opt-in/storage gating, import ordering, native protocol identity, exactly one callsite changed, and read-only callback observations. |
| Shared regressions already run | 50 Modern/Glide3 Python checks; JS persistence/fullscreen fixtures; eight existing Node/WASM probes for configuration, video, fog, fog menu, DirectInput initialization, threads/TLS, FIFO and pause input. Logs: `local/net1-client-*.log`. No new GPU equivalence or single-player race is claimed. |
| First real Safari pair | Build 023424Z, separate documents, both Ready + WSAStartup result 0. Both stopped at the SM_NETWORK assertion after optional IPX rejection. All logs/screenshots retained in `local/net1-safari-startup-v3/`. |
| Post-fix Safari pair | Build 121921Z, both Start clicks reached launcher status Running, temporary MEMFS. Saved under `local/net1-safari-metrics-fix-v1/`. Automated input did not re-establish a recognizable Connect Players screen or reach SM_NETWORK/WSAStartup. The final host screenshot is black; runtime summaries alone do not prove native UI progress. No lobby success or graphical regression diagnosis is inferred. Final logs saved and only this automation session closed. |

The earlier post-fix startup-only observation above is superseded by NET-1B:
host/client both passed SM_NETWORK; host listen succeeded and the native
host-only Single Race lobby showed Host and seven empty slots. The client
address confirmation then trapped, as detailed below. Host and client were
never demonstrated together in that lobby.

There are no results for native TCP handshake, participant assignment, ready
negotiation, multiplayer racing or Windows interoperability.

## NET-1B client address confirmation: demonstrated ABI defect

Pinned Modern executable SHA-256:
`240a083a78ac3b836f0bdf3fe643a1c6568c12eefa5a186a2f6edd808596dca6`.
Its read-only reference is `local/resource-audit-egqtxajs/patch-files/nfs3.exe`.
The original PE, original IAT, verified translations and existing previews were
not overwritten. No code from an Android fork was needed for this fix.

Original failing path: `sub_43f680` -> `sub_49ea70` -> `sub_4a2f50`
(default port 9803) -> `sub_4f5050` -> vtable entry +0x38 -> `sub_4f7670`.
The address field and its copied global both contained terminated `10.0.0.1`.
The failure is not malformed keyboard input or a missing terminator.

At `0x4f76ba` the converter pushes **one string pointer**. The next original
instruction, `E8 3C C7 03 00` at `0x4f76bb`, calls `0x533dfc`. That thunk
jumps through `IAT[0x534694]`. The actual PE import is **ioctlsocket**, token
`0x400a87`, with three stdcall arguments. Its wrapper removes 16 bytes including
the return slot instead of the 8 bytes needed by a one-argument call. This
advances ESP by eight extra bytes, so later POPs restore the wrong saved
registers. `inet_addr` is actually IAT `0x53468c`, token `0x400a85`, reached by
the existing thunk **0x533df0**. `gethostbyname` is IAT `0x534690` and `htons`
is IAT `0x5346c8`; these were not remapped.

Bounded Safari checkpoints in build
`nfs3-net1b-address-preview-20261103T232359Z` show:

| Boundary | Before address conversion | After original conversion | After NET-1 adapter |
|---|---:|---:|---:|
| ESP | 0x111fdc4 | 0x111fdcc | 0x111fdc4 |
| EBP (callback frame) | 0x111fddc | 0x558b60 | 0x111fddc |
| EBX (output byte pointer) | 0x111fdf4 | 0x407f3c00 | 0x111fdf4 |
| Endpoint at callback local | stale bytes | incorrect placement | `02 00 26 4b 0a 00 00 01` followed by zero padding |

The first out-of-bounds access is **0x43f6f0: `mov byte ptr [ebx],1`**, writing
to invalid guest address `0x407f3c00`. It is reached after the converter returns
1. It is not the later UI helper or a network wait. The WASM stack was resolved
with the symbol file belonging to the served build:
`43f680 -> 445e60 -> 44b230 -> 4730d0 -> 4a3db0 -> 524290 -> 5158a0 -> 4f7fa0`.
Evidence: `local/net1b-safari-v1/client-join-result.symbolized.log` and
`local/net1b-safari-trace-v1/client-address-confirmed.log`.

The adapter changes **only the call at 0x4f76bb to the actual inet_addr thunk**.
It does not globally redirect ioctlsocket, change the wrapper ABI, force a
success result, skip the failing store, change guest input, enlarge memory or
catch/ignore the trap. Original argument parsing, endpoint copy and callback
control flow remain intact. This is a NET-1 compatibility adaptation supported
by our binary and observed ABI, not a claim about how an untested Windows
installation behaves. We have not established why this binary's dormant
networking callsite and IAT disagree.

The first local conversion fixture incorrectly populated IAT534694 with the
inet_addr token. Its pass did **not** reproduce the real image. It is superseded
by `web_net1_address_test`, which derives every Winsock IAT entry from the actual
PE and pairs it with verified constructor tokens. The test extracts original
instructions and adapted instructions separately. The original path reproduces
the +8-byte stack drift and EBX=407f3c00; the adapted path preserves ESP, frame,
saved registers and the 20-byte endpoint. It stops explicitly before the
faulting store/next UI subsystem; it does not simulate UI or lobby success.
Logs include the initial fixture setup failures as well as the final pass:
`local/net1b-review-v1/address-real-iat-pass.log` is the acceptance result.

The production callback trace is read-only, limited to 96 checkpoints, with
checked stack snapshots at the conversion boundary. It is enabled only when
generating this NET-1 profile with `--trace`; no per-frame tracing is added.

### Real Safari retest and next boundary

Build **`nfs3-net1b-address-fixed-preview-20261103T234209Z`** was compiled,
linked and staged separately. At 23:44:37 UTC the same ordinary keyboard
entry/confirmation passed `43f6f0`, the UI helper at `43f6f3`, and reached
`43f70c -> sub_49e800`. ESP/EBP/EBX remained correct and the endpoint contained
AF_INET, port 9803 and 10.0.0.1. No OOB, assertion or fatal exception followed
in this observed sequence. Evidence:
`local/net1b-safari-trace-v1/client-fixed-address-confirmed.{log,json,png}`.

`sub_49e800` returned **0** at `43f711`. The client returned to Connect Players;
there is no observed Connect/Connected/Accepted event for this attempt. The
other document was not listening in this retest. This proves the address ABI
repair, not connection refusal semantics or native negotiation. The next bounded
task is to trace the first failed join contract, with a host actually listening;
do not fabricate protocol replies or start a race.

A separate static transport issue remains: the relay keys listener uniqueness
only by port, rather than virtual IP plus port. In the earlier real pair the
client's first listen received 10048 and native code retried another port.
This did not cause the proven address callback corruption and was not changed
in this increment. Bound-connect, socket options and other declared unsupported
contracts remain explicit limitations until a real consumer requires them.

Final checks for this increment:

- NET-1 application and address/guest ABI test targets compiled and linked.
- Node/WASM address regression reproduced the original defect and passed with
  the adapter; the guest ABI/FIFO regression passed again.
- Native stream and real local WebSocket relay regressions passed.
- Five NET-1 Python checks passed. The existing 50-check Modern/Glide3 Python
  suite passed with five explicitly skipped fixtures; no new GPU or race
  validation is claimed for this non-graphical change.
- Final Safari observation had no fatal errors and no persistent mount. Only
  our automation session was closed after collecting the evidence.
- All 24 manifest-listed artifact hashes across main Glide2, stable FullHD
  Glide3, protected NET-1 121921Z and the two new diagnostic/fixed previews
  matched. Main, stable Glide3 and the new NET-1 HTML also matched via HTTP200.
  Evidence: `local/net1b-review-v1/{artifact-integrity-final,http-final}.json`.
- HEAD remains unchanged. No files were staged, committed or pushed. Previously
  pending headless work and reference resources were preserved. Inspection-only
  Python cache changes were restored to their original bytes.

## NET-1B final Git and artifact checks

`git diff --check` passed. Tracked integration files are modified;
NET-1 sources/tests, these reports and the pre-existing headless
files remain untracked. Nothing was staged. HEAD is unchanged. HTTP checks
returned 200 and matched the HTML SHA-256 in each manifest for the main Glide2
page, stable FullHD Glide3 page and corrected NET-1 preview. HTTP consistency
does not validate execution.

## NET-1B reproduction and next bounded check (historical)

The existing project server remains PID 80253, serving
`build/web-modern-texture-clamp` on port 8001. The separate relay process observed
was PID 83215. Check process identity before restarting either; do not start a
duplicate listener or kill an unrelated process.

Current address-corrected build: **`nfs3-net1b-address-fixed-preview-20261103T234209Z`**.

- Host: `http://127.0.0.1:8001/glide3-game-preview/nfs3-net1b-address-fixed-preview-20261103T234209Z/nfs3hp.html?netRole=host`
- Client: `http://127.0.0.1:8001/glide3-game-preview/nfs3-net1b-address-fixed-preview-20261103T234209Z/nfs3hp.html?netRole=client`

Run the relay, if not already running, with `node experiments/net1/relay.cjs`.
Open each URL separately, click Start, then use the native Connect Players UI.
The next investigation is the first failed native join after successful address
conversion. SM_NETWORK and address confirmation have already been exercised.

## NET-1C: join contract and real virtual TCP

### Identity and the original zero result

`sub_49e800` is the native join-session coordinator, not the Winsock `connect`
API. The converted endpoint arrives in EAX; this is a native register ABI,
not a stack-argument stdcall function. The routine saves EBX/ECX/EDX/ESI/EDI/EBP
and returns through its original RET. A final return of 1 follows several
stages: transport setup, an asynchronous session-state wait, and the later
native version/negotiation routine `sub_4a6ce0`. Zero can indicate setup failure,
cancellation or failure in a later stage. It is not universally an error, nor
is it the representation of nonblocking Winsock progress.

The failing attempt with a real listening host is recorded at
`local/net1c-safari-before-v1/client-join-return-before.log`,
00:14:19.337–00:14:19.339 UTC. Original instructions and their translations give
the following concrete failure path:

`49e8d7 -> 4f5850 -> 4f7380 -> 4f5130 -> 4f6c50 -> 4f6490`.

`sub_4f6490` creates AF_INET/SOCK_STREAM, then binds INADDR_ANY with **port zero**.
NET-1 rejected that valid request with WSAEINVAL (10022). The helper consequently
returned INVALID_SOCKET, `4f6c50` failed, and `49e8dc` received zero. The branch
through `49e914` returned zero to callback `43f711` before any connect request.
The isolated native-helper test reproduced this failure before the correction.
This identifies that observed zero as synchronous setup failure.

### Small NET-1 endpoint and ABI corrections

1. `Transport::bind` now allocates a virtual ephemeral source port for port zero
   (49152–65535), retains it for `getsockname`, checks address/port collisions,
   and releases the reservation with the stream. Explicitly bound sockets can
   connect without losing their local endpoint. Exhaustion and invalid states
   fail explicitly. This is a virtual endpoint allocator, not a claim to
   implement all Windows reuse/TIME_WAIT rules. [Winsock bind specifies automatic
   port assignment for zero](https://learn.microsoft.com/en-us/windows/win32/api/winsock/nf-winsock-bind).
2. Relay listener lookup/uniqueness now uses **virtual IP plus port**. Both
   machines may listen on 9803; a duplicate endpoint on one machine still fails.
   The client's assigned source port is carried in Connect and reflected in
   Connected/Accepted. Old previews with an empty Connect payload retain their
   legacy transport behavior. The relay still forwards opaque bytes only.
3. After port-zero binding worked, the next real native call exposed another
   precise ABI mismatch: `4f651b..4f6526` pushes pointer/FIONBIO/socket, but
   **CALL 0x533e50 at 0x4f652b** resolves through the actual PE to one-argument
   `inet_ntoa`. It leaves ESP eight bytes below its required position.
   The NET-1 profile redirects only that call to existing **0x533dfc**, the actual
   three-argument `ioctlsocket` thunk. The fixture derives the IAT from the pinned
   PE: original instructions reproduce -8-byte drift; adapted instructions
   preserve ESP and saved registers and actually set FIONBIO. The previously
   validated one-argument `inet_addr` correction remains separate and passes.

The adapter is in `scripts/prepare-net1-address-profile.py::adapt_socket_setup`,
enabled explicitly with `--socket-abi`. The original PE/IAT and verified generated
C++ are unchanged. Derived translations live in `build/net1c-socket-abi-v1`.
The reason these dormant networking callsites disagree with this binary's IAT
is still unknown; this is not evidence that an untested Windows run fails.

`SO_KEEPALIVE` and `TCP_NODELAY` requests still return WSAENOPROTOOPT (10042),
because browser WebSocket does not expose those guarantees. Native setup ignores
those returns in the observed path. No successful enforcement is claimed.
Nonblocking connect still returns WSAEWOULDBLOCK (10035) until a real relay
completion makes the socket writable, consistent with the
[Winsock connect contract](https://learn.microsoft.com/en-gb/windows/win32/api/winsock2/nf-winsock2-connect).

### Both Safari endpoints: retained evidence

Build: **`nfs3-net1c-tcp-abi-preview-20261104T002934Z`**.
Evidence directory: `local/net1c-safari-abi-v1/`.
The following events belong to the same actual pair at 00:37:12–00:37:13 UTC:

| Endpoint | Observation | Evidence |
|---|---|---|
| Client | Bind port 0 applies 49152; source 10.0.0.2:49152; connect destination 10.0.0.1:9803, nonblocking; socket transport id 4, guest handle 176635 | `client-join-result.log` |
| Client | Relay op 10 Connected, socket 4, port 49152; native `4f5850` returns 1 at `49e8dc`; no address OOB or stack drift | `client-join-result.log`, `client-tcp-summary.json` |
| Host | Listener id 5 on port 9803; relay op 11 Accepted, child 65536 from 10.0.0.2; native accept returns guest handle 179370 | `host-tcp-established.log`, `host-tcp-summary.json` |
| Host | Five native send results: 43, 126, 42, 98, 42 bytes (351 total); machines word changes 0x10000 to 0x20000 | `host-tcp-established.log` |
| UI | Host lobby shows Host and an incomplete `...` row; client shows Connecting / Press escape to cancel | `host-tcp-established.png`, `client-join-result.png` |

Both summaries report temporary MEMFS, no persistent mount and no recorded fatal
error. TCP connection is established; a shared, fully negotiated lobby is not.
The host sends are native protocol activity, not relay-generated EA replies.
Successful `send` means local transport acceptance, not proof of remote guest
`recv` or application-level acknowledgement. No packet identities are inferred
from their lengths alone.

### Exact negotiation boundary and stopping point

The client reaches `49e91f`, testing word `[0x7a2296]`, and calls `sub_4a65b0`
while that word remains zero. That helper pumps native callbacks with
`sub_4e7630` and checks cancellation through `sub_4a64c0`.
`49e970 -> 4a6ce0` is the later protocol/version stage; it has not been observed.

The diagnostic field named `negotiated` prints `[0x7a2296]`; **the label is not a
proven semantic name**. It is a session-progress/exit latch, not a TCP-connected
flag or sufficient proof of negotiation. `sub_4a6500` clears the indexed state
array containing it; `sub_4a68d0` copies 0x7c bytes of native session data then
sets it to 1 at `4a692c`. Other writers include `49ecb0`, `49ecf0`, `4a6470`,
`4a66c0` and `4a69c0`; cancellation/error paths can also set or clear it.
Nothing forces this word in NET-1.

No native `recv` is present in the retained endpoint logs. Those API logs are
bounded, so absence is not a complete receive trace. The 96 join checkpoints
are exhausted by the early `49e91f` loop around 00:37:13.020; they do not prove
the latch remained zero indefinitely. Later client owner snapshots through
00:38:14 show guest entry `0x4f7fa0`, but these are approximate owner snapshots,
not complete lock-hold or worker-progress traces.

Static candidate: the join polling loop has no unconditional VM-release API;
`runThread` holds the shared execution context around translated execution.
The native TCP worker `sub_4f68c0` must execute select/read processing;
`4f6af6..4f6b00` calls `sub_4f6640`, whose `recv(MSG_PEEK)` calls at `4f667a` and
`4f66fb` precede consuming the framed packet at `4f6769`. NET-1's blocking Winsock
waits release and reacquire the existing FIFO VM, but that does not help a guest
polling loop which never reaches such a wait. **Worker starvation is a hypothesis,
not a demonstrated root cause**: callback contents, actual worker progress and
queued receive bytes at the last snapshot are not captured together.

The next narrowly scoped investigation should correlate the first received
transport bytes, the TCP worker's VM acquisition/select result, and the first
native peek/consume/callback dispatch. This distinguishes queued-but-unprocessed
bytes from a packet/consumer contract failure. No EA protocol substitution,
arbitrary sleep, global FIFO change, forced flag or fabricated success has been
added. The current evidence does not justify another runtime correction.

On resuming evidence collection the existing WebDriver session returned HTTP404
`invalid session id`. The saved logs, summaries and screenshots above remain
available; the verified TCP procedure was not repeated to recreate the session.
This limits further live observations, not the already recorded connection.

### Reproduction, tests and preservation

Host: <http://127.0.0.1:8001/glide3-game-preview/nfs3-net1c-tcp-abi-preview-20261104T002934Z/nfs3hp.html?netRole=host>

Client: <http://127.0.0.1:8001/glide3-game-preview/nfs3-net1c-tcp-abi-preview-20261104T002934Z/nfs3hp.html?netRole=client>

The HTTP server remains on port 8001. The verified project relay was restarted
for its endpoint-key correction; the current listener observed is PID 95455 on
127.0.0.1:8002. Verify identity before any future restart. No other server was
terminated. The build uses the existing `build/web-net1-v1` configuration with
`NFS_NET1=ON`, persistent storage OFF, the separate derived address profile and
`build/net1c-address-fixture-v2`. Profile generation requires `--trace
--join-trace --socket-abi`; generation and fixture output are ignored local
directories, never replacements for stable generated code.

Changes are confined to the existing opt-in NET-1 integration plus
`experiments/net1/{stream.h,guest.h,guest.cpp,relay.cjs}`,
`scripts/prepare-net1-address-{profile,fixture}.py`,
`tests/net1_{stream.cpp,guest.cpp,connect.cpp,relay.cjs}`,
`tests/test_net1_profile.py` and this report. CMake adds the isolated
`web_net1_connect_test`. No Android code was copied for these changes.

Completed technical checks:

- NET-1 application and address/connect/guest test targets compile and link.
- Actual PE-IAT Node/WASM fixtures reproduce both original ABI faults and pass
  with the two exact callsite adapters. Native port-zero binding, nonblocking
  pending/completed readiness, source endpoint, stack/registers and close pass.
  These tests use controlled transport events, not an EA handshake simulation.
- Native stream tests and real local WebSocket relay tests pass, including
  endpoint isolation, duplicate binds, source ports, ordered bytes, backpressure,
  partial/peek, FIN and reset. Relay tests use their own ephemeral server.
- Seven NET-1 Python checks pass. The 50-check Modern/Glide3 Python suite passes
  with five explicit skips. No fresh GPU/race validation is claimed for these
  non-graphical changes; stable artifact hashes are checked separately.
- Logs: `local/net1c-review-v1/*-socket-abi.log`, `build-socket-abi.log`,
  `glide3-profile-tests.log`; earlier failed tests remain beside the passes.

No shared renderer, CPU, FIFO, physics or timing source changed. The pre-existing
headless work, original resources and previous previews remain intact. HEAD and
branch remain as recorded above; no staging, commit or push occurred.

Final continuation checks: the existing Node runner explicitly invoked the
connect fixture's main and reported `NET1-CONNECT-ABI-PASS` / `PROBE-EXIT:0`
(`local/net1c-review-v1/connect-final.log`); merely loading its no-initial-run JS
does not execute a test. All seven profile checks passed again. All 315 source
hashes recorded in the served NET-1C manifest match current source bytes.
All 29 artifact hashes across main Glide2, stable FullHD Glide3, stable 010101Z,
NET-1 121921Z, NET-1B 234209Z and NET-1C 002934Z match their manifests
(`local/net1c-review-v1/integrity-final.json`). HTTP200 and matching HTML hashes
were verified for main Glide2, stable FullHD Glide3 and the NET-1C preview
(`http-final.json`). These are integrity checks, not extra gameplay validation.
`git diff --check` passes; the working tree remains intentionally dirty with
the NET-1 and previously pending work. The final continuation changed this
report and retained local inspection evidence; it did not add another runtime
fix or rebuild/restart the already validated TCP pair.
Keep a real host listening when checking the next actual socket/connect/accept
result or explicit error; do not request a generic repeat of the fixed OOB. If the UI
remains black, report that point instead of blind navigation. Do not start a
race. Host/client role in the URL configures transport identity; it does not
itself select the native game's host/join role.

If rebuilding is necessary, preserve the current previews and use:

```sh
source "/Volumes/WD Black SN770 2TB/Development/emsdk/emsdk_env.sh"
export EM_CACHE="$PWD/local/emscripten-cache"
export EM_PORTS="$PWD/local/emscripten-ports"
python3 -B scripts/prepare-net1-address-profile.py \
  --game build/modern-glide3-game-generation-1080-v1 \
  --output build/net1-address-profile-NEW --trace
local/modern-tools-py313/bin/python -B scripts/prepare-net1-address-fixture.py \
  --game build/modern-glide3-game-generation-1080-v1 \
  --binary local/resource-audit-egqtxajs/patch-files/nfs3.exe \
  --output build/net1-address-fixture-NEW
emcmake cmake -S . -B build/web-net1-v1 -G Ninja \
  -DCMAKE_BUILD_TYPE=Release -DNFS_GLIDE3_GAME_PREVIEW=ON -DNFS_NET1=ON \
  -DNFS_GLIDE3_PERSISTENT_STORAGE=OFF \
  -DNFS_GLIDE3_GENERATED_DIR="$PWD/build/modern-glide3-driver-generation-1080-v1" \
  -DNFS3_MODERN_DISASSEMBLY_DIR="$PWD/build/modern-glide3-game-generation-1080-v1" \
  -DNFS3_WEB_DATA_DIR="$PWD/local/web-data-glide3-five-fog-v1" \
  -DNFS_NET1_ADDRESS_TRACE_SOURCE= \
  -DNFS_NET1_ADDRESS_PROFILE_DIR="$PWD/build/net1-address-profile-NEW" \
  -DNFS_NET1_ADDRESS_FIXTURE_DIR="$PWD/build/net1-address-fixture-NEW" \
  -DNFS_WEB_FLAVOR=net1b-address-fixed-preview -DCMAKE_EXPORT_COMPILE_COMMANDS=ON \
  -DNFS_WEB_API_TESTS=ON -DWITH_PEDANTIC_FPU=OFF
cmake --build build/web-net1-v1 --target nfs3hp web_net1_guest_test web_net1_address_test -j4
local/modern-tools-py313/bin/python -B scripts/stage-glide3-game-preview.py \
  --build build/web-net1-v1 --served-directory build/web-modern-texture-clamp
```

NET-2 is not started. First finish the real two-instance native TCP negotiation
and readiness evidence; only then decide whether a subsequent milestone is
justified. All current source changes remain uncommitted.

## Receive-chain diagnostic: established TCP to native EA state

### What is established, and what is not

The earlier NET-1C pair proves client Connected, host Accepted/native accept and
five native host sends totaling 351 bytes. It does **not** prove their arrival in
client `Transport::received`, a readable native select result, guest delivery or
EA callback execution. This increment retains that distinction rather than
reclassifying the old bounded absence of recv logs as a transport failure.

The original frame receiver `sub_4f6640` peeks two bytes, interprets a big-endian
payload length, peeks the complete frame and then consumes it. The two-byte
prefix is framing; it is not the EA message-type byte. The original EA callback
is `sub_4a6440` (`nfs3hp.27.cpp`):

- `4a644c` reads the type byte at EDX.
- `4a644e..4a6456` excludes cancellation (`word[7a22dc] != 0`) and types >= 19.
- `4a645e` dispatches through the actual PE table at `0x55ecbc + type*4`.
- Table entry 0 (`55ecbc`) is `4a6df0`, which copies the following 40 bytes to
  `55ed08`, the native version-string reception buffer.
- Entry 1 (`55ecc0`) is **4a68d0**. It copies **0x7c/124 bytes** from EDX into
  `7a2214` (`4a691d..4a6929`), then stores 1 to word `7a2296` at `4a692c`.
  This is a concrete normal-session path that lets `49e91f` advance to `49e970`
  and the later version check. Other error/cancel writers still exist.

The native state producer `4a66c0`, at `4a684a..4a68a1`, copies that same
124-byte state block and submits 124 payload bytes. A framed 126-byte send is
consistent with this path, but **length alone does not establish that the old
126-byte send is this message**. The new type/target witness is required.
The actual PE dispatch-table entry was inspected directly and is also derived
by the test fixture generator; no handler target is fabricated in production.

### Passive observations and their bounds

Only NET-1 changes. The relay, native EA instructions, synchronization policy,
FIFO admission, renderer and game clocks are unchanged.

- `stream.h` retains cumulative accepted tx/rx bytes, incremental FNV-1a hashes,
  consumed bytes and peek/receive-attempt counters under its existing mutex.
  Hashes cover ordered bytes independently of WebSocket segmentation. They are
  correlation witnesses, not cryptographic authentication or packet identities.
- The first 16 successful sends record stream, guest source, accepted length
  and payload hash. The first 16 actual browser Data callbacks record arrival,
  payload hash and queue snapshot. Data is still owned by the transport, not
  borrowed from browser event memory.
- Read-set checks/readiness are counted in the actual select adapter. These
  count **readiness evaluations per stream**, not API calls; a blocking select
  can evaluate repeatedly after wakeups. `recvCalls` counts transport attempts,
  including retries; `peeks` includes only attempts using MSG_PEEK.
- The first 24 recv results record the validated guest destination, requested
  count, flags, result and a hash read after the real guest copy. No success is
  invented for an absent buffer or empty nonblocking stream.
- Each network waiter has an atomic witness: host thread, guest entry,
  wait-begin count, transport-wake count, VM-reacquired count and current stage.
  Stage 2 is the transport wait; stage 3 is after that wait has completed and
  before the existing VM acquisition returns. It never unlocks the VM an extra
  time or changes the underlying wait/FIFO operation. Counts belong to one
  waiter; they are not exclusive elapsed times and must not be summed as such.
- `--receive-trace` inserts read-only boundaries into derived translations for
  worker entry/select return, native frame receive, its context callback,
  `5126f0`, EA `4a6440`/dispatch, `4a68d0` state publication and version paths.
  A boundary logs at most four times per guest thread, with a 32-boundary table.
  `joinPc`/`workerPc` mean last **retained observed boundary**, not a live PC.
  The join-loop trace now retains its first poll rather than exhausting all
  96 checkpoints in milliseconds. No native instruction is removed or changed.
- The browser-runtime snapshot try-locks only Transport; a busy transport returns
  `{"busy":true}` immediately. It never acquires the VM or dereferences guest
  memory. Four automatic snapshots at 1, 5, 15 and 30 seconds after the first
  actual incoming Data are included in Download log. These are diagnostic
  browser callbacks, not new game/network timers or pacing. There is no perpetual
  per-frame trace or manual marker requirement. Numeric timestamps preserve
  millisecond precision and are compared within their document's clock domain.

Questions resolved by this witness:

| Observation | Supported conclusion |
|---|---|
| Sender accepted-byte hash/length matches receiver rx/queue | Bytes traversed the only WebSocket/relay route and reached client transport |
| Queued bytes remain; waiter stage 3 and wake/reacquire gap persists | The native waiter woke from transport and has not completed VM reacquisition |
| Read-ready increases; guest copy hash matches frame; native callback entered | Readiness and guest delivery progressed; inspect the native type/target next |
| EA type 1 -> 4a68d0 and 49e970 follow | Normal state publication released the join-stage wait; version negotiation is a separate later stage |
| No actual received Data in a fresh run | Do not blame VM scheduling from the old Connecting screen alone |

### Reproducible technical tests

`web_net1_guest_test` now delivers 351 controlled bytes from another host thread
while the test's guest retains the VM. The transport accepts them without guest
memory access or VM ownership. The real adapters report readable select,
perform the native-style length/whole-frame peeks and consume five frames of
43/126/42/98/42 bytes. Exact guest bytes, credit amounts, cumulative hash and
consumption pass; empty read sets subsequently report no readable socket.
An explicitly coordinated transport lock holder also proves the snapshot
returns busy without waiting. Existing blocking recv/FIFO tests still pass.
These are controlled payloads, **not captured EA messages**.

`web_net1_connect_test` additionally takes a controlled 126-byte framed state
message through select/peek/recv and invokes the extracted **original**
`sub_4a6440`. Its actual PE type-1 table target executes the original
`sub_4a68d0`: exact 124-byte state copy and native latch publication pass, with
stack and the dispatcher's saved registers preserved. Cancellation and a type
of 19 do not publish the latch. This exercises the initial `7a2210=0`,
`7a22e4=0` fixture context; it does not validate every game/session mode or a full
peer negotiation. The test sets up fixture inputs only; production never writes
`7a2296` outside native instructions. Unexercised extracted dependencies abort.

Fixtures are derived from the pinned executable and verified generation using
`scripts/prepare-net1-address-fixture.py`; output is
`build/net1-receive-fixture-v1`. Derived observation sources use
`build/net1-receive-profile-v2` and `--trace --join-trace --socket-abi
--receive-trace`. Original PE, generated references and NET-1C preview remain
untouched. Eight profile checks confirm observation removal recovers the exact
original instruction translation and changed anchors are rejected. Native stream
regressions pass; address/connect/guest Node/WASM regressions compile/link and
pass. No new GPU regression is claimed because no graphical source changed.
Evidence: `local/net1-receive-review-v1/` (especially `ea-fixture.log`,
`guest-ea-final.log`, `address-ea-final.log`, `profile-final.log`).

### Safari result, exact limit and one remaining capture

The diagnostic build was launched in Safari with temporary MEMFS. Instrumented
runtime/export and the nonblocking snapshot were observed. Automated menu input
was not reliable enough to reach a fresh connected pair: incidental menu/serial
and exit dialogs were cancelled, no settings were changed and no race started.
This is a limitation of this attempted automation, not evidence that NET-1 TCP
regressed. The test's own WebDriver session was closed; prior real TCP evidence
remains valid. There is **no new real-client rx/select/recv/EA chain result yet**.

No corrective scheduling/transport change is justified by this run. The next
exact missing evidence is the first client rx queue snapshot and its associated
waiter/readiness/EA-dispatch observations in the same attempt.

Current diagnostic build: **nfs3-net1-receive-preview-20261104T033708Z**.

- Host: <http://127.0.0.1:8001/glide3-game-preview/nfs3-net1-receive-preview-20261104T033708Z/nfs3hp.html?netRole=host>
- Client: <http://127.0.0.1:8001/glide3-game-preview/nfs3-net1-receive-preview-20261104T033708Z/nfs3hp.html?netRole=client>

One focused manual capture, if continuing: use the original TCP Host/Join flow
in these two documents with host address 10.0.0.1; leave the client at Connecting
for about 10 seconds, then Download log in **both** documents before cancelling
or reloading. Do not start a race. No console, manual markers, new gameplay or
repeat transport validation is needed: the purpose is solely to collect the
previously missing receive/VM/EA witnesses. The existing loopback relay remains
unchanged and available on port 8002; HTTP remains on 8001. Storage is private
MEMFS only. Stable URLs, saves and all previous previews remain intact.

Final preservation checks: 34 manifest-listed artifact hashes match across main,
both protected Glide3 builds, NET-1/NET-1B/NET-1C and the final receive preview
(`local/net1-receive-review-v1/artifacts-final.json`). Main, NET-1C and the receive
preview return HTTP200 with matching HTML hashes (`http-final.json`). No shared
`src/`, `include/`, `disasm/` or `web/` source changed. This increment changes
`experiments/net1/{stream.h,guest.h,guest.cpp}`, the profile/fixture generators,
`tests/{net1_guest.cpp,net1_connect.cpp,test_net1_profile.py}` and this report;
earlier pending integration/headless work is preserved. `git diff --check` passes.
Branch/HEAD remain `port-web` / `ead2feae9ed5b905ab8f17b8274fffd7dc35ef02`;
the working tree is intentionally dirty. No files were staged, committed or
pushed, and no cleanup or new tool installation was performed.

## Manual receive capture: demonstrated VM retention and NET-1 correction

### Real Safari evidence (033708Z)

The user's two logs are retained outside Git:

- Host: `~/Downloads/nfs3-net1-receive-preview-20261104T033708Z-browser-log.txt`.
- Client: the corresponding `browser-log-2.txt`.

At 03:43:30.722–03:43:30.724 UTC the five host send lengths and payload hashes
match the five client Data arrivals in order:

| Bytes | Sender and receiver FNV-1a witness |
|---:|---:|
| 43 | 146949713 |
| 126 | 4075967938 |
| 42 | 2395199196 |
| 98 | 2575948374 |
| 42 | 2395199196 |

The actual client's socket 4 accumulates 351 received/queued bytes, zero consumed,
no transport error and cumulative hash 2446213573. This closes the previously
missing send -> WebSocket relay -> client queue observation. It does not prove
successful guest recv or EA callback execution; neither occurs in this capture.

Client thread identities within this document (not global cross-tab IDs):

| Role | Host thread identifier | Guest entry / native routine |
|---|---:|---|
| Main game/UI, VM owner | 7476392 | entry `4f7fa0`; join routine `49e800` |
| Native TCP consumer | 131353016 | thread wrapper entry `4df730`; TCP body `4f68c0` |

The TCP body was genuinely active before joining: it entered at 03:43:07.804,
executed select repeatedly, and completed the pending-connect path through
`4f6c36` at 03:43:30.721. The main thread returned from native transport setup
with 1 at `49e8dc` and entered `49e91f` at 03:43:30.729.

All four automatic receive snapshots, from 03:43:31.724 through 03:44:00.724,
show the same stalled TCP waiter: stage 3, began/woke=811, VM-reacquired=810.
Stage 3 is **after** the condition-variable wait has returned and **inside the
attempt to reacquire the existing VM**, not waiting for more network bytes.
Client owner snapshots from 03:43:31.136 through 03:44:11.143 consistently name
main host thread 7476392 / entry 4f7fa0. These approximate owner snapshots alone
would not prove a continuous hold; the blocked-acquisition witness, native path
and coordinated reproduction below establish the dependency. Durations from
different threads are not added as exclusive time.

Evidence extraction and matching witnesses:
`local/net1-join-admission-review-v1/manual-evidence.json`.

### Why socket 3 is checked but socket 4 is not

The select adapter copies the caller's fd sets at entry, as required for that
operation. A newly created/connected socket does not insert itself into an
already pending select call. The old set in this run contains the listener
socket 3, explaining its 1616 read-set evaluations. These are evaluations, not
1616 distinct API calls. Socket 4 has zero read-set evaluations because the
native worker cannot complete the current select and build the next set.

The original TCP worker rebuilds sets through `sub_4f6570`. Its branch at
`4f6591..4f6594` deliberately excludes the currently pending connection at
`context+0x38`. The connected path `4f6c36 -> 4f6aac` sets connection+0x24 to 1
and clears that pending pointer. Main's success path `4f700e..4f7015` adds the
connection to the native list before returning. The next worker iteration is
where the completed connection can be added to the read set. No membership is
invented by the adapter, and there is no evidence to justify changing native
activation flags or the fd-set builder.

### Demonstrated cause

`WinApplication::runThread` holds its execution context around translated
execution. `49e91f -> 4a65b0 -> 4e7630/4a64c0 -> 49e91f` is a native polling
loop, not a blocking Winsock call. It has no unconditional VM-release boundary.
The native callback pump can find no completed receive to dispatch while the
separate TCP worker is blocked trying to acquire the same VM. That worker must
progress to recv/queue native data before the EA state handler can naturally
publish word 7a2296. The dependency is:

`main holds VM while polling EA state -> TCP worker needs VM to receive/process
-> EA state cannot be published -> main continues polling while holding VM`.

This is **retention of the VM across a native asynchronous wait**. It is not
failure of WebSocket delivery, an empty socket waiting for data, nor the old
FIFO overtaking defect. FIFO orders contenders only when ownership is released;
it cannot preempt a thread that never releases. Shared mutex/FIFO code is not
changed. Whether later negotiation exposes another native activation or protocol
contract is still a separate question, to be observed after this hold is removed.

### Bounded correction and reproduction

Before implementing the correction, the Node/WASM fixture reproduced the hold
with an explicitly queued FIFO contender and a real controlled frame in the
transport. It executes 500 iterations extracted from `49e91f..49e93a`: zero
receiver entries and no latch publication. A teardown-only control release then
lets that same receiver run the original fd-set builder, real select/peek/recv
adapters and the original EA type-1 dispatcher/handler. That establishes the
cause without changing guest state to simulate successful negotiation.

`scripts/prepare-net1-address-profile.py --join-admission` now adds **one host
compatibility call before the original CALL at 49e929**, retaining all original
instructions, flags tests, callback pumping, cancellation and return paths.
`net1::joinAdmission`:

1. Applies only to native transport kind 2 / join phase 3 in this opt-in NET-1
   profile. Without queued execution-context contenders, it does nothing.
2. Releases and reacquires the existing execution context through its existing
   public APIs/FIFO, including the pre-unlock graphics-retirement hook.
3. Borrows no guest buffer across the handoff and accepts CPU by const reference.
   It writes no native state, packet, return value, register or clock.
4. Adds no sleep, timer, frame limit, network timeout or global scheduling rule.
   Unexpected nested VM ownership fails explicitly after restoring lock depth;
   it is not silently unwrapped.

The corrected native polling fixture admits the already queued receiver at that
exact boundary. The original fd-set builder includes the socket, select returns
readability, recv delivers the controlled frame and original `4a6440 -> 4a68d0`
publishes the latch. The next native poll reports its Advanced branch. This is
not the final return from 49e800 or proof of a complete peer/version handshake.
The coordinated receiver is a test entry that directly invokes the original
EA callback after real adapter delivery; it is not execution of the complete
native `4f68c0` worker/packet-queue/callback-pump chain. That complete path still
requires the Safari acceptance below.

Acceptance checks also cover unchanged saved registers/ESP, TLS, native flags,
x87/MMX storage, no CPU mutation on an idle boundary, no handoff outside the
TCP/join context, and the retirement hook being invoked while VM ownership is
still held. Three consecutive fresh Node/WASM runs pass. Synchronization uses
a queued-contender semaphore plus an actual waitingCount assertion, not timing
sleeps. A test expansion exposed stale semaphore notifications from prior owner
readmission; the fixture now drains completed-case notifications before starting
a new contender and verifies it is genuinely queued. That fixture failure and
initial compile failure are retained alongside passing logs, not classified as
runtime defects.

Sources/fixtures: `experiments/net1/{guest.h,guest.cpp}`;
`scripts/prepare-net1-address-{profile,fixture}.py`;
`tests/{net1_connect.cpp,test_net1_profile.py}`. Derived files are separate under
`build/net1-join-admission-profile-v1` and `build/net1-join-fixture-after-v1`.
No generated C++ or reference executable was edited manually. Before-fixture
and before-profile outputs remain intact. Nine profile checks pass, including
exact recovery of the original translation when the single admission call is
removed and rejection of changed instruction anchors. Existing guest receive/
FIFO and address ABI Node/WASM regressions pass. There are no changes to the
relay, shared VM/mutex, renderers, physics, simulation frequency or saves.

Evidence: `local/net1-join-admission-review-v1/{before.log,guarantees-final.log,
repeat-1.log,repeat-2.log,repeat-3.log,guest-regression.log,
address-regression.log,profile-regression.log}`. Controlled test payloads are
not the user's captured EA packets; no successful Safari negotiation is inferred
from these tests. No new GPU rendering or race validation is claimed.

### Isolated preview and exact remaining acceptance

Build **nfs3-net1-join-admission-preview-20261104T120456Z**, private temporary MEMFS:

- Host: <http://127.0.0.1:8001/glide3-game-preview/nfs3-net1-join-admission-preview-20261104T120456Z/nfs3hp.html?netRole=host>
- Client: <http://127.0.0.1:8001/glide3-game-preview/nfs3-net1-join-admission-preview-20261104T120456Z/nfs3hp.html?netRole=client>

The correction has not yet been validated in an actual Safari join. No further
menu automation or race was run in this increment. For one focused manual
acceptance, close only previous NET-1 test documents to free the relay's two
roles, use the usual Host/Join TCP flow, and download both logs about 10 seconds
after client confirmation, before cancelling/reloading. Do not start a race.
Expected new evidence: `net1-join-admission`, resumed TCP waiter, socket-4
read checks/recv consumption, then original EA dispatch and 49e970/version
progress or the next explicit failure. If the client still waits, the retained
snapshots identify the next hold/consumer boundary; do not force a ready state.

Previous previews (including 033708Z and NET-1C), principal, stable Glide2/3 and
reference resources are preserved. The existing HTTP8001 and relay8002 listeners
were inspected and left running without restart. No cleanup, dependency install,
commit, push or changes to the Git index occurred.

Final checks: all 39 manifest-listed artifacts across principal, protected
Glide2/3 and NET-1 previews (including 033708Z and this new build) match;
all 315 sources listed by the new manifest match, and its derived profile records
`joinAdmission=true`. HTTP200 plus matching HTML hashes were checked for
principal, 033708Z and 120456Z. Evidence: `integrity-final.json` and
`http-final.json` in the review directory above. `git diff --check` passes;
shared `src/`, `include/`, `disasm/` and `web/` remain unchanged. Branch/HEAD are
still `port-web` / `ead2feae9ed5b905ab8f17b8274fffd7dc35ef02`; pending and
untracked work is preserved without staging.

## NET-1 milestone: manual two-Safari lobby validation (2026-11-04)

This section supersedes the pending Safari acceptance above. The user manually
completed the original TCP/IP Host/Join flow in two real Safari instances with
**nfs3-net1-join-admission-preview-20261104T120456Z** and confirms lobby access.
The test did not start a multiplayer race. No new game execution or automated
menu navigation was needed to review this evidence.

The original downloaded logs remain outside Git:

- Host: `~/Downloads/nfs3-net1-join-admission-preview-20261104T120456Z-browser-log.txt`.
- Client: the same stem with `-browser-log-2.txt`.

### Transport and original EA negotiation

| UTC / witness | Host | Client |
|---|---|---|
| 12:40:01.765 | Relay Accepted, listener 5, child stream 65538; native `accept` returns guest handle 134906. | Relay Connected, stream 4, retained source port 49152. |
| Initial native sends | 43 + 126 + 42 + 98 + 42 = 351 bytes. | Original native receiver peeks and consumes the framed messages; these are no longer stranded in the queue. |
| 12:40:01.811–.815 | Host continues its original lobby flow. | EA kind 0 dispatches to `4a6df0`; kind 1 to `4a68d0`; native publication at `4a692c` releases the join wait. `49e970` is reached, the original version check returns 1 at `49e986`, and `sub_49e800` returns 1 at `49e9bd`/`49e9c2`. |
| 12:40:01.820–.825 | — | Original kind 2 callback `49b2b0` and kind 3 callback `49b310` execute. |
| 12:40:02.216–.219 | Receives the client's 98-byte reply, executes original kind 3 callback `49b310`, and sends another 98 bytes. | Sends 98 bytes through the native socket adapter. |

The actual native version identity remains `27, 2.0`. Its successful consumer
return, rather than merely logging that string, establishes the client's version
acceptance in this join. No protocol fields, compatibility result, native latch
or return value were forced by the adapter.

| End-to-end stream witness | Sender | Receiver |
|---|---|---|
| Host → client | 449 bytes, cumulative FNV-1a 3827876282 | 449 received and consumed, same hash, zero queued, error 0 |
| Client → host | 98 bytes, cumulative FNV-1a 1952382654 | 98 received and consumed, same hash, zero queued, error 0 |

Hashes correlate the ordered captured streams; they are not a security or
general protocol-correctness claim. The client's 18 recv calls include 12 peeks,
which do not count as additional consumed bytes. Its stream-4 read-set checks
continue from 74 to 2088 across the automatic snapshots, with six ready checks.

The join-admission counter settles at 37 handoffs. The final client snapshot
retains `joinPc=0x49e9c2` and latch 1. Its native TCP worker continues transport
wait/wake/VM readmission and is sampled in stage 2 (waiting for transport), rather
than remaining stuck in stage 3 while the main join poll holds the VM. Host
handoffs/latch remain zero because the host does not execute the client's join
wait. This is consistent with their different roles, not a host failure.

### What is and is not demonstrated about the lobby

Both endpoints report `machinesWord=0x20000` (two machines), with host flag 1
and 0 respectively. Original kind-2 and kind-3 record handlers execute. Inspection
of the pinned translation in `nfs3hp.25.cpp` establishes that `sub_49b2b0` copies
40 bytes to `0x79f8f0` and publishes `0x7a2298`; `sub_49b310` copies a 96-byte
slot record to `0x79f5f0 + slot*96`, publishes `0x7a229a`, and conditionally
rebroadcasts through the original host path. The logs therefore demonstrate
initial record delivery and basic two-machine agreement alongside the user's
confirmed lobby access.

They do **not** expose complete participant/option values or compare all records
at both endpoints. The diagnostic `localPlayer=0` alone does not establish peer
identity or slot ownership. Agreement of displayed names, selected cars/colors,
track/rules, changes to options, readiness and start transitions remains
unverified. The shared lobby should not be described as fully synchronized on
this evidence. Reconnection after joining, more than two participants, Internet
deployment, Windows interoperability and multiplayer racing are also untested.
The relay still transports opaque bytes; each browser runs the original local
game simulation, not a relay-authoritative replacement.

Neither log contains a recorded assertion, abort, fatal JavaScript exception,
`net1-error` or `net1-join-error`. Known unsupported IPX/socket-option and
Emscripten `mprotect` warnings remain; their presence is not hidden or relabeled
as complete API compatibility. No race-speed, race-audio or rendering validation
is inferred from this lobby-only run.

### Checkpoint review and regressions

Only NET-1 sources, isolated generation/fixture scripts, tests, compile-gated
preview integration and this report are in scope. No game executable, DLL,
resource, generated translation, preload data, save, screenshot, downloaded log
or built preview is intended for Git. Separate untracked headless and workspace
space-review work remains intact and excluded.

Review evidence is retained under ignored `local/net1-checkpoint-review-v1/`:

- Nine pinned-profile Python tests pass, including instruction-anchor rejection,
  reversible read-only checkpoints, the two callsite ABI repairs and exactly one
  join admission boundary. No test is skipped in this local run.
- Native C++ stream and real Node/WebSocket relay tests pass: ordered bytes,
  fragmentation, credits, partial/peek reads, endpoints, FIN/reset/refusal,
  isolation, closure and reconnection. These are transport tests, not EA peers.
- Existing NET-1 Release game and three WASM test targets are up to date under
  `cmake --build build/web-net1-v1 --target nfs3hp web_net1_guest_test
  web_net1_address_test web_net1_connect_test -j8`. No source or served artifact
  is regenerated to create this checkpoint.
- Node/WASM guest, address and connect probes all exit 0. The original native
  join-retention fixture reproduces 500 blocked polls; its adapted counterpart
  admits the queued consumer through existing FIFO, delivers through actual
  select/peek/recv adapters and executes the original EA state handler. These
  controlled fixtures remain distinct from the successful real Safari chain.
- All 50 Modern Glide3 Python checks pass. Eight existing Node/WASM regressions
  pass for configuration, video, fog, fog menu, DirectInput initialization,
  threads/TLS, FIFO admission and pause input. They exercise the existing
  single-player test artifacts; no new single-player race or GPU comparison is
  claimed for this checkpoint.
- Persistence, persistent/temporary launcher and fullscreen Node fixtures pass.
  Storage uses isolated doubles, not the user's IndexedDB databases. An initial
  fullscreen invocation used a nonexistent test path; the actual
  `scripts/check-web-fullscreen.cjs` passes on correction. Both invocation logs
  are retained; this was not a product/test assertion failure.
- All 39 manifest-listed artifacts match across eight protected principal,
  stable Glide2/3 and NET-1 directories, including the validated 120456Z preview.
  All 315 source hashes recorded by that preview match the current functional
  sources. Its manifest records `joinAdmission=true`. Documentation is updated
  after the build; functional source correspondence is unchanged.
- Shared `src/`, `include/`, `disasm/` and `web/` have no changes against the
  preserved baseline. Removing only the `NFS_NET1` include/install guards from
  the shared preview entry recovers the baseline source exactly; removing its
  conditional HTML notice recovers the baseline template exactly. Thus there is
  no change to renderers, physics, simulation clocks, FIFO, fog or save formats.
  `NFS_NET1` remains OFF by default and incompatible with persistent IDBFS.

The main URL, existing HTTP8001/relay8002 processes and all previous previews
remain available without replacement. No cleanup, dependency installation,
protocol replacement or NET-2 implementation accompanies the checkpoint.

## Follow-up: NET-2A passive coherence audit

The NET-1 checkpoint was published as
`bc0ec6e56afc4756eaa4cdd797607aed69c79cab` on `origin/port-web`.
The separately authorized NET-2A investigation starts from that checkpoint;
see [NET-2A lobby coherence](net2a-lobby-coherence.md). Its new opt-in profile
observes original records, consumers and UI text submission without modifying
protocol/state. The validated NET-1 preview and principal remain intact.
NET-2A's manual Safari lobby check now confirms correct visual updates without
retained screenshots; native logs corroborate the captured player/option records
and departure/rejoin. Starting a race then froze the lobby. See
[NET-2B transition diagnosis](net2b-race-transition.md); this is not a confirmed
crash or a validated multiplayer race. NET-2A/2B changes remain uncommitted.


## Follow-up: NET-2C phase-1 barrier admission

The user-supplied 143511Z Safari logs identify host `0x4a6ab0` and client
`0x4a6b87` retaining the VM while native phase-1 publication requires its queued
receiver. The client already returned from its first phase-1 call and waits in
the second. See [NET-2C phase-1 admission](net2c-phase1-admission.md) for exact
bytes, original callbacks, bounded host/client reproductions and the opt-in
correction. The separate MEMFS preview requires manual confirmation of both
barrier exits and the next phase. Multiplayer racing is not validated. All
NET-2 changes remain uncommitted; the NET-1 checkpoint and previews are intact.


## Follow-up: NET-2D Synchronizing diagnosis

The corrected NET-2C capture confirms both original phase-1 returns per endpoint.
The host then retains the VM waiting for per-machine resource checkpoint 15;
the client has replied to 15 and waits for 16. The six pending bytes are on the
host, contrary to the initial endpoint summary. See
[NET-2D synchronization diagnosis](net2d-synchronizing-diagnosis.md). Only tests
and documentation change in NET-2D; the proposed narrow phase-15 handoff is not
implemented. Progress beyond Synchronizing and multiplayer racing remain pending.


## Follow-up: NET-2E host ACK 15

[NET-2E](net2e-host-ack15-admission.md) adds a separate opt-in host-only handoff
for expected ACK 15 at `0x4a6ab0`, with exact ownership/contention/cancellation
guards and the existing retirement/FIFO primitive. NET-2C phase 1 is preserved;
16 and subsequent barriers are not admitted. Node/WASM proves the original
callback publication and pending/ready decisions; both corrected Safari
transitions remain pending. Prior artifacts, main URL and saved data are intact.


## Follow-up: NET-2F barrier 16

The real NET-2E capture demonstrates original host ACK-15 publication/clearing
and return, followed by its native request 16. The client receives six bytes but
retains the VM waiting at `0x4a6b87`; the request is not consumed or dispatched.
Host wait `0x4a6ab0` depends on the client reply not yet produced. See
[NET-2F barrier-16 diagnosis](net2f-barrier16-diagnosis.md). A bounded client-16
control reproduces this dependency; no admission for 16 or gameplay build is
implemented. Both Safari instances remain unvalidated beyond Synchronizing.

## Follow-up: NET-2G complete synchronization audit

[NET-2G synchronization map](net2g-synchronization-map.md) inventories all 26
direct barrier callsites and the guarded two-machine startup sequence: up to
12 invocations, 11 distinct identifiers, before the first world update.
It separates resource checkpoints, configuration/input setup, runtime control,
teardown and other waits. It proposes a paired whole-barrier Node/WASM test and
one caller-scoped startup admission contract, rather than another per-ID patch.
No new policy, preview or browser run is implemented; full reply/ACK16 and
progress beyond Synchronizing remain unvalidated.

## Follow-up: NET-2H paired whole native barriers

[NET-2H paired harness](net2h-paired-native-barriers.md) executes complete native
barriers, framing and EA callbacks in two isolated Node/WASM processes over the
existing real relay. Twenty paired controls demonstrate client request16
starvation, its original reply, then host ACK16 starvation and original completion.
Twenty further paired runs complete all twelve audited barrier invocations;
resource loading, conditional mode guards, input synchronization and game entry
are explicitly outside that component coverage. No production admission policy
or preview changes. Actual Safari progress beyond Synchronizing remains pending.

## NET-2I experimental common startup admission

See [NET-2I implementation and acceptance boundary](net2i-common-barrier-admission.md).
The new opt-in profile uses generated host-side caller scopes at the 12 audited
CALL sites and the two native pending PCs. It replaces the overlapping
phase1/host15 pending hooks only in this new profile; join admission and the
preserved NET-2C/NET-2E artifacts are unchanged. No native return PC is fabricated.

The actual production helper passes 20/20 paired retention16 tests and 20/20
paired twelve-invocation sequences: 520 barriers and 520 original callbacks.
The original NET-2H harness is retained and passes separately. New controls
cover scope/frame/thread identity, cancel/terminate, depth/contenders and the
other native pending-state guards. The relay, ABI, FIFO, pause, ownership,
configuration, persistence-controller and log-export regressions pass.

Preview: `nfs3-net2i-common-barrier-preview-20261110T043042Z`, separate MEMFS
host/client routes on8001. No saved databases or stable files are replaced.
Actual resource/config/input loading and reaching a race in both Safari
instances remain pending; harness barrier completion is not game-entry proof.
The first different native wait must be documented before broadening policy.

## NET-2J: manual NET-2I startup acceptance and runtime pause stop

The two supplied NET-2I Safari logs confirm matching consumption and return of
all12 startup invocations and actual race entry, also confirmed manually by
the user. This does not validate complete multiplayer races or all controls.
See [NET-2J causal diagnosis](net2j-escape-runtime-diagnosis.md).

The Escape-associated freeze is later: both main threads retain their own VM
in runtime barrier8 at `4a6ab0`/`4a6b87`, reached through the original
`4c56c7` call. Client has six pending bytes; native clocks and presentation
progress stop. Observer phase4 is hidden-page eligibility, not native pause.
The test-only paired reproduction passes20/20; no production correction or
new preview is implemented. NET-2I startup admission remains unchanged.

## NET-2K: experimental runtime8 admission

[NET-2K](net2k-runtime8-admission.md) adds the independently audited runtime CALL
`4c56c7 -> 4a6a10(30,8)` with an explicit Runtime8 context and native cursor/
coordination guards. The twelve startup sites, EA protocol and shared FIFO/
graphics-retirement mechanism are preserved. Other runtime barriers stay out
of scope. Actual-policy paired tests and all historical harness variants pass;
complete native pause/menu/resume still requires the two-Safari test.

Preview: `nfs3-net2k-runtime8-preview-20261110T122646Z`, separate host/client
routes on8001, temporary MEMFS and no real browser saves. Runtime8 counts,
original callbacks/publications/consumptions and bounded post-call milestones
are retained in cached Download log evidence. No stable artifacts are replaced.

## NET-2L: NET-2K manual pause acceptance; Continue waits9 → 1

The two supplied NET-2K Safari logs and the user's observation confirm race
operation, original pause-menu entry and Runtime8 completion at both ends.
This validates pause entry, not the full Continue cycle. See
[NET-2L Continue diagnosis](net2l-continue-diagnosis.md).

Continue input reaches the client WndProc and native ring. The client processes
the host's original request9, replies, and advances to1. The host holds its VM
at `4a6ab0` waiting9 with six reply bytes queued; its receiver cannot readmit.
The client holds `4a6b87` waiting1, which the host has not yet sent. Both keep
native pause set and stop presenting. Startup/Runtime8 policy counters remain
13/13 because the four Continue callsites are deliberately outside that policy.

The test-only paired native9→queue-reset→1 reproduction passes20/20 controlled
retention cases and20/20 admitted sequences, with160 original callbacks/returns.
Historical NET-2H/I/K harness regressions pass. A four-callsite Continue admission
is proposed only; production, NET-2K preview, stable builds and saves are unchanged.
No new preview, cleanup, commit or push is performed.

## NET-2M: explicit Continue context, manual resume pending

[NET-2M](net2m-continue-admission.md) adds only the four independently audited
Continue callsites in `4c5720`: HOST `4c588d`/`4c58af`, CLIENT `4c59f0`/`4c5a0c`,
with original `(20,9)` then `(20,1)`. An explicit Continue kind prevents reuse of
startup phase1 authorization. Existing pending-state, owner/depth/contender,
graphics-retirement and FIFO contracts remain intact; native messages and
pause clearing are unchanged.

Actual-policy Node/WASM passes20 retained9→1 cases and20 admitted sequences,
with160 original callbacks and160 native barrier completions. Historical
NET-2H/I/J/K/L, ABI/thread/FIFO, graphics, relay, persistence and download
regressions pass within their documented scope. New cached schema3 diagnostics
identify Continue sites, returns and native post-return/pause-clear milestones.

Preview: `nfs3-net2m-continue-preview-20261110T220353Z`, separate HOST/CLIENT URLs
on8001, temporary MEMFS only. The two-Safari Continue cycle, resumed clocks/world
and presentation still require manual evidence. Neither a single ACK nor a
component test validates complete resume. All69 prior protected artifacts and eight
unrelated files are unchanged; no cleanup, commit or push.

## NET-2N: Safari Continue acceptance

[NET-2N](net2n-safari-continue-validation.md) accepts two original bilateral
Continue9→1 cycles in `nfs3-net2m-continue-preview-20261110T220353Z`. Both endpoints
record original callbacks/ACK consumption/native returns, pause clearing and
subsequent world/HUD and presentation progress, matching the user's functional
confirmation. This closes the specific Continue retention defect for this session.

Later stream closure and CLIENT teardown explain why HOST has more local
pause/resume returns and ends paused while CLIENT ends outside race. Those later
returns are not additional paired validations; the initiating menu choice and
general exit/peer-loss behavior remain unvalidated. Production and all artifacts
are unchanged; no new preview, cleanup, commit or push.

## NET-2Q: accepted two-Safari multiplayer lifecycle checkpoint

[NET-2Q](net2q-multiplayer-validation.md) consolidates the NET-2 chronology and
acceptance boundaries. The user confirms that NET-2P completed a real race in
two Safari instances: HOST and CLIENT reached results with their times, then
returned to the main menu without blocking. The user's log review confirms the
HOST's original `(120,7)` barrier return and native continuation. Earlier
NET-2N evidence separately validates the original Escape/Continue cycle.

The checkpoint preserves the original EA protocol and narrowly scoped VM
admission, with no new admission or runtime change during closure. This is
acceptance of the documented sessions, not all tracks, settings, network
conditions, results-exchange branches or more than two machines. The isolated
NET previews remain temporary MEMFS; single-player builds and saves are intact.
