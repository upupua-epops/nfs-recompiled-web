# Unified browser runtime

The unified preview starts from `9f5a4a4`. Open `/nfs3hp.html` and choose
**One Player** or **Connect Players → Network (IPX)** in **Game Setup**.
Leave the active mode through the native menus to switch modes in the same page.

## Browser and server

The former MAIN build already included the EA IPX menu and maintained the
persistent Glide3 profile. The dedicated CLIENT added the room directory,
the same-origin transport configuration, and LiveKit. Both used the same
packed game data. The release recipe now produces one persistent browser
program with the dedicated transport and voice enabled. The relay serves
the HTML, JavaScript, WASM, data, music and room routes from that same origin.
In Docker, the existing HTTPS gateway serves the same routes through TLS.
The browser opens IPX during EA’s entry to **Connect Players** and releases the
endpoint when EA presents **Game Setup** again. An idle page or a One Player
session uses none of the relay's 17 connections. During multiplayer, the
same connection stays with the client from discovery through race and lobby.

EA checks IPX at `0x44061c` before drawing **Connect Players**. If that check
fails, EA marks the IPX button unavailable at `0x440635`. The PE-verified
hook starts real relay registration before the check and reuses the socket
wait’s VM release and FIFO readmission. EA still performs its original
provider check, socket creation and node assignment.

The dedicated HOST remains a separate WASM and Node process for each active
room. The build still prepares the dedicated EA objects, starts rooms on
demand and reads immutable assets by byte range. The relay retains the
17-connection capacity, which includes the dedicated HOST and 16 player
slots. LiveKit membership continues to follow admission and departure from
the room. IPX and LiveKit keep their existing room membership and transport contracts.

## Existing profiles

Keep the same browser profile, scheme, hostname and port when replacing a
deployment. On the traditional deployment, the canonical address still
uses `mainPort` and defaults to `http://127.0.0.1:8001/nfs3hp.html`. On Docker,
the HTTPS origin remains the same for users who previously played through
`/play/`. The path change keeps the same IndexedDB origin. The persistent
namespace stays `/nfs3-glide3-user` with the existing manifest, validation and
transaction format. This covers native saves and configuration, reward
history, earned addon IDs and saved web settings already on that origin.

An older standalone IPX page on a different port used temporary native
storage. Any browser-only settings saved on that separate origin remain
there and are inaccessible to the unified page. A preview on a different
port and a change of protocol or hostname likewise have their own browser
storage. Test migrations using the same isolated origin before and after
the update. Use a fresh browser profile or an explicit
`?storageTestRoot=/nfs3-storage-test-*` namespace for test data.

The build retains the existing One Player gates for career results and
addon availability. IPX continues to apply the native class, role and
mode restrictions. Room-only settings stay with each dedicated HOST.
