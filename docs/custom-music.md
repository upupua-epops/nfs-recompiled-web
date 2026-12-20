# Custom music

The web client discovers a fresh collection when it opens. Place MP3 files directly inside these directories.

| Directory | Used by |
| --- | --- |
| `music/menu/` | Frontend menus, including Multiplayer lobbies |
| `music/race/` | The local player's racing soundtrack |

On Ubuntu with Docker, use the `music/` folder next to `compose.yaml`. The private bundle includes both empty subdirectories and Compose mounts the folder at `/opt/nfs3/music` read-only. Use `mkdir -p music/menu music/race` if upgrading an existing deployment. Files and directories must be readable and traversable by the container user. For a traditional server package, create the same two subdirectories alongside `service`.

Add, remove or atomically replace an MP3 from Ubuntu. Reopen the game to refresh the choices. The server and container can keep running. Existing tabs keep the list they opened with. A file removed or replaced while a tab is open can fall back to the EA soundtrack when the browser next requests it.

## In the game

Open **Options → Audio** and use **Menu Tune** and **Racing Tune** independently. The native EA controls, menu input and slider behavior are used.

| Selection | Playback |
| --- | --- |
| **Original** or an EA track | Use the native selection and playback logic. |
| **Custom - Shuffle** | Shuffle the category locally and cycle through all playable tracks. |
| **Mixed - Shuffle** | Randomly choose the starting source, then alternate EA music and shuffled MP3s. EA keeps its normal sequencing during its slot. The player allows at least 12 seconds of native music before switching at an observed stream change, with a 90-second audio-time slot for continuous streams. |
| A named MP3 | Select the track directly and repeat it. |

Use **Done** to retain both selections and **Cancel** to restore them. The MP3 preferences use the browser's storage for the current origin and a stable ID based on the category and filename. Replacing a file under the same name preserves its selection. Moving or renaming it changes the ID. Each empty category keeps its complete original selector.

Titles and artists come from ID3 when available. Untagged files use the filename. EA's list uses its own font, so labels can be shortened or transcribed. The selector has a capacity of 2,045 MP3 entries per category. The player's **Menu Music** and **Race Music** sliders set the corresponding gain. The launcher's **Game Volume** applies an additional gain. Custom tracks pause while the game is paused or the tab is hidden. Race and menu transitions switch to the corresponding selection.

## Implementation

The same-origin catalogue reads bounded ID3 metadata. Audio uses byte-range requests and a reusable browser media element. The game opens one track at a time. The dedicated HOST uses its original asset and audio paths and does not enumerate or read the music mount.

The frontend reserves disjoint 16-bit text IDs for the port's native menu extensions. `include/lib/frontend_text_ids.h` defines and checks the complete intervals at compile time.

| Resolver | Reserved IDs |
| --- | --- |
| Menu Tune | `0x6000–0x67ff` |
| Racing Tune | `0x6800–0x6fff` |
| Expanded car selector | `0x7000–0x705f` (96 entries) |
| Garage | `0x7e00–0x7e53` (4 fixed labels and 80 addons) |
| Web Controls | `0x7f20–0x7f3f` |

Previously the expanded car selector shared the Menu Tune base, so the IPX list could display music modes and MP3 titles in place of car names. Both native car-list producers and the car text resolver use the separate car range. Vehicle IDs, native selection indices, rewards, music selection persistence and the resource manifest are independent of these transient frontend text IDs.

The browser build extends the original EA tune lists through the existing list and text resolver hooks. Native tune indices remain within their original label arrays. On the client, once the browser reports active MP3 playback, the EA mixer continues executing the original calls, callbacks, cursors and gains. It routes the identified soundtrack voice's additions to a scratch output while continuing to mix other voices normally. Playback timing and shuffle stay in the browser. Voice Chat uses its existing LiveKit audio path.

An empty folder, unavailable catalogue, invalid track or blocked playback leaves native music available. A subsequent trusted interaction can resume the browser audio context. Only use audio you have rights to serve. The server offers these files to people who can reach the game origin. The repository and Docker build context exclude the local `music/` tree.
