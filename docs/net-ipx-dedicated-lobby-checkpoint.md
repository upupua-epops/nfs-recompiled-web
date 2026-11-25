# Dedicated EA IPX through NET-IPX-18B

This experimental checkpoint is based on `2a94bf4db86464725c38ea043e989e68b166ca35`.
It adds an opt-in, temporary MEMFS profile for a dedicated HOST, a Glide3
FullHD browser client and a loopback room relay. The main build and its
TCP fallback retain their existing profiles.

## Why this design

The authoritative-server experiments had to reproduce and synchronize
EA state across a different protocol, including collision state,
prediction and presentation. Their partial results did not establish
parity for an entire race. This checkpoint uses the original EA IPX
simulation path. Each full client runs EA and consumes original
commands, ACKs and HOST credits. The dedicated process runs the EA
coordinator without a local driver, physical window or GL context.
That leaves each of the sixteen tested driver slots available to a
participant. The relay routes IPX datagrams and manages named room
processes and creator controls. It does not simulate a race.

The room service binds creator actions to the owner's IPX node and live
roster. The HOST handles Ready and Start through EA. The creator can
request the native close for everyone, and an individual Quit only
removes that participant. The experimental HOST uses CPU surfaces for
the frontend operations that need them and omits verified presentation
emission in the dedicated profile. Node runs the test launcher and
WASM HOST in this workflow. This checkpoint does not specify a
production runtime or public service.

The normal Single Race grid keeps rows 1–8 and pairs slots 9–16 with the
opposite lanes in the same eight longitudinal rows. Start shuffles the
occupied human slots once and distributes the 16 grid words in the
existing EA type-5 configuration. Network slot and grid slot are
independent. Hot Pursuit uses the original interceptor catalogue and
separate native placement. Start checks each pilot's interceptor and
Ready state.

## Evidence and scope

All runs below used loopback, temporary MEMFS and traffic Off. The
campaign identifiers refer to local archives. The branch contains
source and the harnesses, and the original records remain in the lab.

| Scope | Observed result | Local evidence |
| --- | --- | --- |
| Native End with 16 pilots | Two Safari and 14 light clients, plus the slotless HOST. Both Safari reached GO. EA consumed 16 original EarlyQuit32 ACKs and 16 Finish7 ACKs. The 16 connections cleared and the HOST exited with status 0 without a signal. Separately, individual Quit removed the creator's connection and the survivors continued. | `net-ipx-17d/evidence/rooms-global-end-r6`, `rooms-creator-quit-r1` |
| Two simultaneous races | Two named rooms on one loopback relay. Two dedicated HOSTs and four Safari, two pilots per room. All four passed GO, the recorded active window overlapped, and each HOST consumed only the inputs of its room. After A closed with status 0, B continued and accepted a new input sequence. B then closed with status 0. | `net-ipx-17d-checkpoint-clean/evidence/dual-active-r2` (`named2/named4`) |
| Compact grid and shuffle | At 9 and 16 pilots the HOST and both Safari agreed on the unique shuffled slots. The additional lanes did not extend the eight rows in Hometown. The Corvette clearance check found a minimum 3.08 m between envelopes. The two Safari kept control of their network slots. At 16 the creator also reopened a lobby without reloading after the previous HOST exited. | `net-ipx-18a/evidence/normal-9-grid3-r1`, `normal-16-grid3-r1` (`grid3/grid2`) |
| Hot Pursuit | Two Safari chose their interceptors separately. Both reached GO as police with the pursuit objective on the HUD. The HOST consumed acceleration, steering and neutral in each slot, then exited natively after the creator ended the race. A second campaign exercised native Lobby Mode and Start with both pilots in Pursuit Corvette. | `pursuit-race-grid3-r1`, `pursuit-native-race-r16` |
| Native name and settings | Cancel in EA's dialog started no HOST. Confirm created one named room and EA took the creator directly to the lobby in player row 0. Both lobbies saw changes to Opponent Car, Class Restriction and Driving Assist in Single Race. Original PE guards allow the first two in Hot Pursuit, and limit Driving Assist to Single Race. The last mode claim is a code audit. This follow-up stopped before Start. | `native-options-lobby-r6`, plus `native-options-control-r2` |

The final native name/options validation used `lobby-options1` and
`nfs3-glide3-fullhd-ipx-17b-native-options4-20261125T221854Z`.
In the name/options run the OCR mixed the showroom background into
the creator's Assists value. The archived capture and the corrected
offline verifier both confirmed `Assists On` in the two lobbies.
The room catalogue notes distinguish logical EA player row 0 from
machine identity and relay connection order.

Sixteen places means **two full Safari and fourteen light clients**
in the 16-pilot tests. The two simultaneous races used four full
Safari across two separate two-pilot sessions. These runs do not
establish 16 full clients, LAN play, WAN play or an Internet exposure
model. The relay supports the tested administrative and routing behavior
in loopback. It has not been qualified for a public deployment.

## Rebuild and exercise from a clean checkout

Use the archived, local NET-IPX-17D r6 input project restored with its
v51 dependency package. These inputs include the Modern PE and driver,
original EA data, generated client and headless translations, the
headless link objects and `build/server-1b/libnfs_core.a`, and Capstone.
Keep them outside Git. An existing r6 restoration is usable even
without its deployed r6 client and HOST. The client manifest template
comes from the protected v51 bundle's
`originals/ipx17a-client-room-v42/build-info.json`. The builder checks
the PE identity and the packaged data digest.

To prepare the inputs from the archived bundles, run the local r6
restorer from a repository containing the base commit. Set `BASE_REPO`
to that repository and `V51` to the archived v51 restoration bundle.

```sh
python3 -B "$BASE_REPO/local/net-ipx-17d-checkpoint/restore.py" prepare \
  "$BASE_REPO/local/net-ipx-17d-inputs" --repo "$BASE_REPO" \
  --emsdk "$NFS_EMSDK" --v51 "$V51"
```

The tested tools were macOS 26.2 ARM64 and Safari 26.2, Emscripten
6.0.13, Node 24.19.0, Python 3.13.3 for the HOST and Python 3.15
for the local test tools, CMake 4.4.4, Ninja 1.13.2 and Capstone 5.0.7.
Use a private Emscripten cache and ports directory. An offline rebuild
can seed both from the restored project before compiling. No resources
or generated binaries are checked in.

```sh
export NET_IPX_PROJECT_INPUTS=/absolute/path/to/restored-r6/project
export NET_IPX_CLIENT_REFERENCE=/absolute/path/to/v51/originals/ipx17a-client-room-v42/build-info.json
export NFS_EMSDK=/absolute/path/to/emsdk
export NET_IPX_NODE="$NFS_EMSDK/node/24.19.0_64bit/bin/node"

mkdir -p local/dedicated-ipx
cp -Rp "$NET_IPX_PROJECT_INPUTS/local/net-ipx-17a/emscripten-cache" \
       "$NET_IPX_PROJECT_INPUTS/local/net-ipx-17a/emscripten-ports" local/dedicated-ipx/
bash tests/dedicated-ipx/build.sh host checkpoint
bash tests/dedicated-ipx/build.sh client checkpoint
python3 -B tests/dedicated-ipx/check-grid-build.py checkpoint
python3 -B tests/dedicated-ipx/hometown_grid_geometry.py
"$NET_IPX_NODE" --test tests/test_netipx17a_room_frames.cjs \
  tests/test_netipx17d_named_rooms.cjs tests/test_netipx18a_room_controls.cjs \
  tests/netipx7_loopback.test.cjs
```

The build outputs are `build/ipx17b-{host,client}-checkpoint`.
Use a new suffix for another build. The reconstructed client had the
same packaged data and symbol-table digests as native-options4.
The client HTML/JS/WASM and the HOST JS/WASM had different digests.
This is a reconstruction of the source profile. The original binaries
remain in their local archive for byte-exact comparisons.

For a manual lobby check, run
`bash tests/dedicated-ipx/serve.sh checkpoint manual wide`. Open
`http://127.0.0.1:8067/nfs3hp.html` in Safari. The launcher starts
EA in MEMFS. Select **Connect Players → Network (IPX) → Create Game**.
The relay starts the dedicated HOST after the name is confirmed.
Use the same URL for the guest and choose the room in Join. Quit the
lobby and use Ctrl-C in the relay terminal to close the test service.
The profile `legacy` uses the previously tested two-pilot room roster
and is useful for four Safari in two two-pilot rooms. The normal wide
profile is used for the 16-pilot case.

For the automated lobby check, stop the manual relay first. Enable
Safari **Allow Remote Automation** locally and leave the desktop
session unlocked. The following command owns loopback ports 8067 and
4474 for its lifetime and stops before Start.

```sh
bash tests/dedicated-ipx/prepare-safari.sh
python3 -B tests/dedicated-ipx/validate-grid.py checkpoint-lobby 2 \
  --host checkpoint --client checkpoint --native-name --native-options --lobby-only
```

Success is `Native Create cancel and confirm verified with guest in
lobby`. Test artifacts are written under `local/dedicated-ipx/evidence`.
The underlying grid runner can attach light clients for the mixed
capacity trial. Its older `grid3/grid2` race modes correspond to the
archived builds and do not imply that all races were rerun on the
reconstructed native-options profile.

The separate no-Safari probe exercises two real dedicated HOST
processes and requires both to close autonomously when their rooms
stay empty. Run it with port 8067 free.

```sh
NET_IPX_18A_HOST=ipx17b-host-checkpoint NET_IPX_18A_CLIENT=ipx17b-client-checkpoint \
  "$NET_IPX_NODE" tests/probe_netipx17d_named_hosts.cjs \
  "$PWD/local/dedicated-ipx/evidence/checkpoint-two-hosts"
```

For this checkpoint both builds completed from the separate checkout.
The package, PE and Hometown geometry checks passed, along with
19 Node tests. The new two-Safari lobby check passed Cancel, Confirm,
Join and the three settings. The two-HOST probe reported two native
vacancy closures. No new race was started for the checkpoint.

## Deferred and excluded

- **Restart.** The grid code sorts on a new Start. The dedicated N=9
  test reached GO, but Restart was unavailable. EA action 2, phase 10,
  a second GO and preservation of the assigned grid at runtime remain
  pending.
- **Original traffic.** The active recipe selects Off and leaves the
  traffic-storage profile disabled. Registering eight traffic cars was
  observed, but Original was not confirmed with traffic moving in both
  Safari. One archived attempt stopped before one Safari's ACK5.
- **Traffic multipliers and between-machine play.** Pending. The
  capacity preflights did not clear the traffic multipliers. No physical
  LAN or cross-network trial is claimed.
- Generated builds, original EA assets, save data, credentials, logs,
  captures, old authority experiments and standalone historical probes
  are outside the checkpoint. The published `port-web` branch remains
  the existing main release.
