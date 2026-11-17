# NET-4 — Native TCP topology and feasibility for 3–8 players

## Decision

**The retained NET-3 session already uses native Client-Server with two machines.**
It is not necessary to invent a server protocol or replace Peer-to-Peer to test
that mode. Three or more browsers are nevertheless unsupported by the current
experimental infrastructure: several relay identity/admission limits and the
explicitly two-machine VM-admission policy must be addressed independently.
Removing a WebSocket connection limit alone would not make a race work safely.

This is analysis only, on published `port-web`
`2aebc321510ad853b75c0c28bcc7e7c9cdb8181b`. No functional source, runtime policy,
build, preview, relay process, saved data or network packet is changed/generated.
No game/browser session, race, build or new runtime test is run. No commit/push
or cleanup. The eight unrelated files remain untouched.

## Evidence and confidence

Sources are the current repository, the existing Modern translation
`build/modern-glide3-game-generation-1080-v1/nfs3hp.*.cpp`, and the pinned original
Modern executable SHA-256
`240a083a78ac3b836f0bdf3fe643a1c6568c12eefa5a186a2f6edd808596dca6`.
A read-only PE comparison verifies **2,658 distinct instruction records in24
functions, zero mismatches**. Evidence extracts and structured log projections
are ignored under `local/net4-topology-review-v1/`; nothing generated there is
intended for Git. This does not claim exhaustive native-network coverage.

The complete original NET-3 failure-session logs were already preserved and
parsed in NET-3A. This audit reuses their actual bounded lobby snapshots, not
constructed session state:

| File / source lines | Observation |
| --- | --- |
|`nfs3-net3-automatic-role-preview-20261111T155506Z-browser-log-2.txt`, H572/H595 and later snapshots | HOST, two machines, local machine0, session DWORD at offset120 =1. First post-join sample16:09:51.932Z. |
|`...-browser-log.txt`, C593/C616 and later snapshots | CLIENT, two machines, local machine1, the same offset120 =1. First sample16:09:51.976Z. |

HOST has earlier one-machine serialized snapshots with that field0; those are
not proof that the subsequent two-machine race used Peer-to-Peer. The field is
refreshed by native session publication. All retained two-machine snapshots
examined here have1. These logs include actual lobby and race entry, followed by
the pre-correction early-Quit failure. Their file hashes and full failure
chronology are in [NET-3A](net3a-early-quit-barrier32.md).

The user subsequently accepted NET-3A automatic roles, Create/Join, race entry,
early exit from both roles and repeated lobby return. No additional successful
session logs were attached to the closing request, so this audit does **not**
claim to have decoded the topology of every later run. Native Client-Server is
proven for the concrete retained NET-3 session, not assumed from two players or
from the relay's HOST/CLIENT labels. Explicit two-browser Client-Server testing
can reuse the current preview; the final successful run's mode can be checked
with the already available session snapshot if needed.

## Original selection and native fields

| Contract | Native evidence / meaning |
| --- | --- |
|Topology selector | `sub_43f320`, `.11.cpp:8514`, builds the original Create dialog. Calls`4d1850` with text IDs`0x1b/0x1c` and help IDs`0x1f/0x20`. Original key table at`561c44` maps these to `kTextPeerToPeer`, `kTextClientServer` and their corresponding help strings. Label keys at`540d84/540d94` are PE-backed. No modified menu resource is involved. |
|Live native topology | DWORD`[7a22e4]`:0 = Peer-to-Peer;1 = Client-Server. The original selection pointer table`5556e0` contains `&5f3fe4`, `&7a22e4`,0,`&6fd50c`,`&5f3fe0`; the generic menu edits the native fields. `5f3fe4` is an associated UI selection field, not a second network preference. |
|TCP Create dialog initialization | `43f421..43f484`: saves provider selection in`5f3fe8`. For selector1 (the TCP branch in`43f875..43f87f`), `43f44c..43f457` initializes topology1. Therefore the examined TCP Create path defaults to Client-Server; the original UI can change it. Provider selector0 also initializes1; selector2 initializes0. Those selector ordinals must not be confused with the Winsock transport-kind number. |
|Create / capacity descriptor | `sub_43f7e0` calls`49e5f0` with native TCP kind2 at`43f87f`. `49e6b5..49e6ca` sets descriptor DWORD`[7a046c]` to2 for topology0, otherwise8. This demonstrates the original advertised session capacity; it is not proof that every downstream capacity check or eight-player path has been validated. |
|Serialized topology | `sub_4a66c0`, `.27.cpp:12052`, `4a66e5..4a66fe` copies the live topology to`[7a228c]`, offset120 in the124-byte session record at`7a2214`. Original type1 distribution passes that record through`4a60e0`. |
|Client adoption | `sub_4a68d0` copies the124-byte original record; `sub_49e800`, `49e970..49e975`, adopts`[7a228c]` into`[7a22e4]` after actual session delivery. It does not independently choose a contradictory Client-Server flag. |
|Provider / role / phase | `[55e71c]=2` means TCP. Word`[7a22da]` means native HOST role. DWORD`[7a22e0]=3` is the established EA phase. These are **different fields** from topology0/1; neither automatic relay role nor phase3 identifies Peer-to-Peer/Client-Server. Topology2 takes a distinct provider-specific path, e.g.`4a6103..4a610a`, outside this TCP audit. |

No evidence requires a new persisted preference or a new launcher control to
choose the native modality. Existing Create/Join actions remain authoritative.

## Native topology differences

| Area | Peer-to-Peer0 | Client-Server1 | Evidence / confidence |
| --- | --- | --- | --- |
|Capacity | Original descriptor announces2 | Announces8 |`49e6b5..49e6ca`, confirmed. Eight machine names and eight slot mappings already exist in the session record. |
|Connection graph | Two endpoints; send path routes through first peer connection | Clients route through their HOST connection; HOST can address one peer or fan out to its live peer records |`4a60fd..4a6126`, `4a61ed..4a637d`, confirmed code. This is a native star, not a browser-to-browser full mesh requirement. |
|Sockets / port | Native AF_INET/SOCK_STREAM | Same TCP provider; additional accepted connections at HOST |`4f6490` creates`socket(2,1,0)` at`4f649f` and binds at`4f64e8`; `4f7450` uses that helper and`listen(...,5)` at`4f74fe`. `43fd10` reads configured port`6fd1dc`, default`0x264b`=9803. No topology-dependent alternate port is demonstrated. |
|Receive worker | Existing native worker dispatches the peer | The same worker traverses a connection list and multiple fd sets |`4f68c0`, `.42.cpp:7665`: up to64 fd entries (`4f697c/4f6995`), select`4f6a1e`, accept`4f6a66`, per-connection loop`4f6ac9..4f6b84`, framed receive`4f6b00 →4f6640`, original callback`[...+40]` at`4f6746`. Not a single hardcoded accepted socket. |
|Lobby | Two-party session can use the common session/player/options records | HOST enumerates accepted peers, assigns machine indices and publishes common records to each recipient |`49eae0`: loops native connection records; `49ec23` increments count. `4a66c0` rebuilds machine table and per-recipient local index (`4a6896`) before publication. Confirmed structure; three-browser delivery is untested. |
|World controls |`4c60c0` sends native type6 with local control data; receiver handles the peer | HOST collects controls into per-player rings; HOST type6 publication uses a33-byte buffer, CLIENT consumes the packed per-player controls |`4c60cd..4c614f` checks topology1/HOST and calls`4c6870`; `4c61ff..4c622c` CLIENT branch iterates native player count. Other branch sends6 bytes at`4c61a0..4c61ce`. `4c6530/4c66a0/4c6ae0` use topology-specific cursor/credit decisions. Confirmed code; this is not permission to change tick cadence or declare HOST authoritative for all physics. |
|Barriers | Common original type4 request/reply/ACK routine | Same routine, HOST waits for each native peer |`4a6a79..4a6ab0` iterates machine indexESI, uses`7a21f0+4*ESI`, per-peer ACK`7a22ba+2*ESI` and gate`7a22ca+2*ESI`; `4a6c63..4a6c84` resolves actual connection to machine before storing ACK. No hardcoded two-peer assumption in those original instructions. |

Native TCP connection records have108-byte stride in the examined EA table at
`7a22e8`; live flag is record+36. HOST has up to seven remote records, plus its
local machine. Machine count is word`7a2276`; local index is word`7a2278`;
eight signed player-slot-to-machine words begin`7a227a`. Eight96-byte player
records at`79f5f0` are distinct from eight machine slots. An AI/player slot is
not a transport endpoint; stream handles must not be used as player identities.

The listen backlog5 is a native call argument, **not an established limit of
five connected players**. It concerns pending accepts. Do not replace it with8
without a demonstrated problem. Likewise64 fd entries do not prove a complete
64-player game: the original game tables and declared session capacity are8.
The IPX startup path near`4f5c10/4f63d0` is not used as evidence for TCP support.

## Actual browser-side limits

| Component | Demonstrated current limit / support | Consequence |
| --- | --- | --- |
|WebSocket upgrade |`experiments/net1/relay.cjs:56`: `clients.size>=2` rejects another endpoint with HTTP503 | Third browser cannot register in the existing relay. |
|Neutral IP allocation |`relay.cjs:24`: only10.0.0.3/10.0.0.4 | Raising only upgrade capacity leaves no third automatic endpoint address. |
|Role registry |`relay.cjs:21,29`: roles map admits one member per numeric role; both explicit HELLO and automatic ROLE reject a second CLIENT with10048 | Need one unique HOST and a set of CLIENT endpoints, not a globally unique CLIENT role. Same-URL role selection can be retained. |
|Routing / links |Listeners keyed by virtual IP+port; per-endpoint stream/link maps and globally allocated accepted IDs. Automatic connect requires CLIENT→HOST (`relay.cjs:37`); seven links per endpoint (`:38`) | Structurally suitable for a HOST with seven clients. This is static support, not a successful multi-client test. Repeated links/half-close cleanup must remain bounded. A peer mesh is unnecessary for the audited native CS route. |
|HOST alias |`relay.cjs:36`:10.0.0.1 resolves to the registered HOST endpoint address | Can remain one stable HOST alias while clients receive distinct identities. Do not use registration order to assign roles. |
|Flow control |64KiB per-direction credit,16KiB transport chunks; `relay.cjs:14` destroys a connection if queued WebSocket output exceeds128KiB | Multiple streams can aggregate on HOST's one WebSocket. This is a risk needing measurement, not evidence of current packet loss or a justified change to credit/backpressure. |
|Virtual Winsock |`stream.h:50,79`:64 mapped streams and accept queue bound8; `guest.cpp::select/fdIsSet`: up to64 guest handles; accept returns a distinct mapped child | No demonstrated singleton-stream restriction in the adapter. Buffers/credit are per stream, while one transport/WebSocket multiplexes them. Multi-client correctness, simultaneous readiness and close isolation are unverified. |
|Current VM admission |`barrier_admission.h:111`: indexed callerECX<2; `:168`: machine count exactly2; `:172..175`: HOST waiting indexESI==1, ACK/gate for peer1, connection`7a21f4` | Independently prevents the audited common policy from yielding in a three-machine session. Must audit dynamic machine/peer checks, not just lift relay caps. |
|Diagnostics / harness |Phase counter list covers15/16 and23/24; paired harness has exactly HOST/CLIENT and two-machine fixtures | Additional native resource phases17..22/25..30 are not fully represented. Two-machine20/20 results cannot certify third-client ACK routing or ownership. Counters are not protocol logic. |

Legacy `phase1Admission`/`hostAck15Admission` helpers contain some dynamic peer
checks, but the current verified overlay calls **common `barrierAdmission`** at
the two wait PCs. The old helpers are not a substitute for auditing the active
NET-3A policy and must not be enabled to bypass its safety conditions.

## Multi-machine synchronization implications

Reuse [NET-2G](net2g-synchronization-map.md) for original callsites and conditional
branches, and [NET-2H/NET-2I](net2i-common-barrier-admission.md) for the paired
proof boundary. Original `sub_49bab0` loops over the native machine count:

* HOST/CLIENT resource barriers: `15+i`, calls`49bb07/49bb83`.
* HOST redistribution barriers: `23+i`, calls`49bc3b/49bc5c`.
* Then31 (`49acea`) and the existing conditional13,3/4,5/6 routes.
* Each HOST barrier can wait for several peer ACKs, whose connection→machine
  identity comes from the original callback. A resource-loop index is not the
  same thing as HOST's current peer-wait index.

For N machines the existing mapped startup path expands to
`1 →1 →(15..14+N) →(23..22+N) →31 →[13] →[3→4] →[5→6]`.
When all those conditional branches are taken, this is12 invocations for N=2,
14 for N=3 and24 for N=8. These are static expansions of identified loops,
not executed multi-machine coverage or a guarantee that every game mode takes
the same path. No new callsite is authorized merely because an identifier lies
within those ranges.

Pause8, Continue9/1, teardown7, early Quit32 and summary33 must also retain
per-peer identity and original routing. CLIENT2's departure must not reset
CLIENT1's stream or overwrite its ACK slot. Native cancel/timeout/inactive-peer
paths remain authoritative; no fabricated ready flags or ACKs can test this.

## Risks and bounded implementation/test plan (not implemented)

| Stage | Minimal work / evidence | Acceptance / stop condition |
| --- | --- | --- |
|0 — Explicit two-browser CS baseline | Use the existing accepted MEMFS preview and original Create menu; select Client-Server explicitly. Existing logs already establish that mode1 ran with two machines. No new backend implementation is needed for this step. | Decode session offset120=1 on both, original two-participant names/mappings, race/pauses/exit/return still work. Reuse matching existing evidence rather than repeating a generic test. No changes to two-player defaults are required. |
|1 — Isolated multi-endpoint transport | In a future separate experimental profile/relay, permit up to8 distinct endpoints, unique stable virtual addresses, one HOST and multiple CLIENT roles. Preserve role-confirmation serials, active-link rejection, HOST alias, byte-only routing and the legacy two-endpoint profile. | Three endpoint registration/claim/release; HOST accepts two independent streams; exact per-stream delivery/credit/close/error isolation. Test HOST not first opener, duplicate HOST rejection, duplicate CLIENT admission, stale serials and repeated join/leave. Do not claim EA lobby/race validation from transport-only tests. |
|2 — Original three-machine lobby | Execute original Create/Join in three isolated VM instances with native callbacks and the existing transport. Keep browser saves unmounted. Add passive fields only if existing snapshots cannot distinguish connection, machine index, slot and recipient-local index. | All three show machine count3, unique original indices/names and coherent relevant session options. Original session records establish membership; do not write test ACKs/machine counts. If the native join route stalls, audit its exact PC/owner before proposing any new admission. |
|3 — Scoped multi-peer admission harness | Separately audit the existing allowed callsites for N=3..8. Replace assumptions about peer1 and index<2 with validated machine-count/frame/peer-slot relationships only after proof. Retain depth1, actual contenders, pending-state checks, graphics retirement, FIFO and cancellation. | Original barriers16/17 and24/25 plus all peers' replies/ACKs/returns; test peer2 pending while peer1 satisfied, reversed arrival, disconnect/cancel, invalid index/connection, wrong caller/role and no contender. Complete original startup with three isolated instances before a Safari race. Stop at any unverified caller/context. No global yielding. |
|4 — Three Safari race and lifecycle | Only after transport/lobby/harness gates pass: three Safari instances, original Client-Server, identical settings and temporary sessions. No protocol or simulation replacement. | All enter/advance, original clocks and presentations progress, pauses/Continue, early Quit from each role, unaffected remaining participants, original results/lobby/rejoin. Browser/GPU/VM load must be measured separately from network stalls. Do not reduce quality to hide overload. |
|5 —4 through8 players | Expand sequentially after each prior stage, retaining per-stream and per-peer observations and eight-slot bounds. Exercise simultaneous joins, departed-slot reuse and aggregate flow control before changing memory limits. | Every participant has correct identity/options and all original barrier outcomes; no unexpected drops, timeouts or cross-client resets; original simulation/presentation metrics under comparable load. No claim that three players proves eight. |

The first implementation proposal should therefore be **an isolated three-endpoint
transport/role test**, followed by original three-machine lobby coverage and a
separate audited multi-peer VM harness. It should not bundle renderer changes,
new game protocols, authoritative server simulation, broad VM yielding, larger
buffers or changes to physics/timers. The two-browser CS mode itself is already
present; the unresolved work is multi-endpoint infrastructure and verified
multi-peer admission/lifecycle behavior.

## Preservation and remaining uncertainties

Only this English report is added to versioned-source paths. Ignored evidence
contains read-only extracts/check results. No packages, ACKs or native states are
synthesized; no browser is opened. Stable/accepted artifacts and unrelated files
are verified against their prior fingerprints. No user database/save is opened.

Not demonstrated: which successful later manual sessions chose which menu row;
all optional lobby-option semantics; multi-client socket lifetime under load;
three-way original callback scheduling; aggregate WebSocket backpressure;
third-client physics/input agreement or full race performance. Native structures
and code establish feasibility, not end-to-end3–8-player compatibility. There is
no evidence here justifying changes to the relay flow-control window, native
backlog, clocks, VM FIFO or race logic.
