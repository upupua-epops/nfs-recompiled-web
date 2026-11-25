"""Exercise the experimental Dedicated IPX room over loopback in Safari."""

import argparse
from contextlib import ExitStack
import json
import os
from pathlib import Path
import re
import struct
import subprocess
import sys
import time
import traceback
from urllib.request import urlopen

from hometown_grid_geometry import clearance


CHECKOUT = Path(__file__).resolve().parents[2]
LAB = Path(os.environ.get("NET_IPX_LAB", CHECKOUT / "local/dedicated-ipx")).resolve()
NODE = os.environ.get("NET_IPX_NODE", "node")
PORT = 8067
DRIVER = 4474


def log_text(path):
    return path.read_text(errors="replace") if path.exists() else ""


def native_setting_value(rows, label):
    anchor = next((row for row in rows if row["x"] < .28 and label in row["text"].lower()), None)
    if not anchor:
        return None
    values = [row["text"].strip().lower() for row in rows if .22 < row["x"] < .50
              and abs(row["y"] - anchor["y"]) < .021]
    value = " ".join(values)
    if label == "driving assist":
        # OCR sometimes appends text from the background car showroom.
        state = re.match(r"assists (?:on|off)\b", value)
        return state.group() if state else None
    return value or None


def stop(process):
    if process.poll() is None:
        process.terminate()
        process.wait(timeout=12)


def verify_http(url, process):
    limit = time.monotonic() + 15
    while process.poll() is None and time.monotonic() < limit:
        try:
            with urlopen(url, timeout=1) as response:
                return json.load(response)
        except OSError:
            time.sleep(.2)
    raise RuntimeError(f"Listener unavailable at {url}, exit={process.poll()}")


def placement_rows(log, label="placement"):
    pattern = (
        rf"\[ipx18a-{label}\] machine=(\d+) row=(\d+) slot=(\d+) segment=(\d+) "
        r"lateral=(-?\d+) forward=(-?\d+) x=([\d.-]+) y=([\d.-]+) z=([\d.-]+)"
    )
    result = {}
    for machine, row, slot, segment, lateral, forward, x, y, z in re.findall(pattern, log):
        pose = [int(slot), int(segment), int(lateral), int(forward), float(x), float(y), float(z)]
        result.setdefault(int(machine), {}).setdefault(int(row), pose)
    return result


def wire_grid(relay_log, host_node, slots_by_row):
    configs = {}
    options = {}
    for entry in map(json.loads, relay_log.read_text().splitlines()):
        if entry["event"] != "wire":
            continue
        for _, link, raw in entry["rows"]:
            source, destination = link.split(">")
            native = bytes.fromhex(raw)[11:]
            if source != host_node or len(native) < 11 or native[:4] != b"\xeadat":
                continue
            if native[10] == 2 and len(native) == 50:
                options.setdefault(destination, set()).add(native[35])
            if native[10] == 5:
                chunks = configs.setdefault(destination, {})
                payload = native[11:]
                assert chunks.setdefault(native[6], payload) == payload
    if len(configs) != len(slots_by_row) or any(len(chunks) != 11 for chunks in configs.values()):
        return None
    for destination, chunks in configs.items():
        data = b"".join(chunks.values())
        assert len(data) == 2192
        assert list(struct.unpack_from(f"<{len(slots_by_row)}I", data, 2128)) == slots_by_row
        assert options[destination] == {1}, (destination, options)
    return sorted(configs)


def native_lobby(host_log, safari_logs, safari_nodes, light_logs, players):
    host_roster = (f"[ipx17a-dedicated-roster] machines={players + 1} players={players} "
                   "localMachine=0 slot0Machine=1 slot1Machine=2")
    if host_roster not in host_log or light_logs.keys() != set(range(2, players)):
        return None
    machines = {"client1": 1, "guest1": players}
    for side, machine in machines.items():
        if players == 2:
            witnessed = f"[ipx17a-lobby-address] machine={machine} node={safari_nodes[side]} " in host_log
        else:
            log = safari_logs[side]
            # The detailed HOST address trace stops before the highest seats.
            # Bind the native machine witness to this Safari's own IPX node.
            nodes = set(re.findall(r"\[netipx1\] ready /netipx1/ipx17b node=([0-9a-f]{12})\b", log))
            if nodes != {safari_nodes[side]}:
                return None
            witnessed = re.search(rf"\[ipx17a-opponents\] pc=49a84d ms=[\d.]+ machine={machine}\b", log)
        if not witnessed:
            return None
    bots = {}
    members = list(range(1, players + 1))
    for machine, log in light_logs.items():
        rows = [json.loads(line) for line in log.splitlines() if line.endswith("}")]
        roster = next((row for row in rows if row["event"] == "roster" and row["total"] == players + 1), None)
        if roster is None:
            return None
        assert roster["machines"] == members and roster["assigned"] == machine and roster["slot"] == machine - 1, roster
        bots[machine] = roster
    return {"host": host_roster, "safariMachines": machines, "lightRosters": bots}


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("name")
    parser.add_argument("players", choices=(2, 8, 9, 16), type=int)
    parser.add_argument("--host", default="grid3")
    parser.add_argument("--client", default="grid2")
    parser.add_argument("--pursuit", action="store_true")
    parser.add_argument("--native-lobby", action="store_true",
                        help="select track and Hot Pursuit and start through the native lobby")
    parser.add_argument("--native-name", action="store_true",
                        help="cancel and confirm in the original name dialog, then check Join")
    parser.add_argument("--native-options", action="store_true",
                        help="check the creator's native Class, Opponent Car and Driving Assists controls")
    parser.add_argument("--options-control-create", action="store_true",
                        help="use the existing room service directly as a control for the native dialog")
    parser.add_argument("--lobby-only", action="store_true",
                        help="verify the native roster and Ready, then close the lobby before Start")
    args = parser.parse_args()
    os.environ.setdefault("NET_IPX_LAB", str(LAB))
    if not re.fullmatch(r"[a-zA-Z0-9-]+", args.name):
        parser.error("Expected a new evidence name")
    if args.pursuit and args.players != 2:
        parser.error("Hot Pursuit uses two Safari slots")
    if args.native_lobby and not args.pursuit:
        parser.error("The native lobby trial uses Hot Pursuit")
    if args.native_name and (args.players != 2 or not args.lobby_only):
        parser.error("The native name trial stays in the two-Safari lobby")
    if args.native_options and not args.native_name:
        parser.error("The options trial uses a native Create in the two-Safari lobby")
    if args.options_control_create and not args.native_options:
        parser.error("The control creation is only for the isolated options trial")
    if subprocess.run(["lsof", "-nP", "-iTCP:8067,4474", "-sTCP:LISTEN"]).returncode != 1:
        raise RuntimeError("Test ports must both be free")

    output = LAB / "evidence" / args.name
    output.parent.mkdir(parents=True, exist_ok=True)
    output.mkdir(mode=0o700)
    artifacts = CHECKOUT / "build" / f"ipx17b-client-{args.client}"
    manifest = json.loads((artifacts / "build-info.json").read_text())
    assert manifest["storage"] == "temporary-MEMFS-only" and manifest["storageRoot"] is None
    environment = {k:v for k,v in os.environ.items() if not k.startswith(("NET_IPX_", "NFS_IPX", "NET_SERVER_"))}
    environment.update(
        NET_IPX_PROJECT_INPUTS=os.environ["NET_IPX_PROJECT_INPUTS"],
        NET_IPX_NAMED_ROOMS="1", NET_IPX_17D_LEGACY_ROOM_ROSTER="1" if args.players == 2 else "0",
        NET_IPX_17A_START_HOT_PURSUIT="1" if args.pursuit else "0",
        NET_IPX_17A_START_TRACK1="1" if args.native_lobby else "0",
        NET_IPX_17D_TRAFFIC="off", NFS_IPX8D_RAW="1",
        NFS_IPX_TEST_PORT=str(PORT), NFS_IPX_TEST_CAPACITY="17", NFS_IPX_TEST_ALLOW_NODE="1",
        NFS_IPX_TEST_ARTIFACTS=str(artifacts), NFS_IPX_TEST_ID=manifest["id"],
        NET_IPX_ROOM_HOST=f"ipx17b-host-{args.host}", NET_IPX_ROOM_EVIDENCE=str(output),
    )
    if not args.lobby_only:
        environment["NFS_IPX_TEST_CREDIT_TRACE"] = "1"
    if args.native_options:
        environment["NET_IPX_18B_ROOM_OPTIONS"] = "1"
    assert (CHECKOUT / "build" / environment["NET_IPX_ROOM_HOST"] / "simhts_probe.js").is_file()
    host_log = output / "host-1.log"
    relay_log = output / "relay.log"
    g = {}
    host = lambda: log_text(host_log)
    room = "Tracklab" if args.native_name else "Pursuit A" if args.pursuit else "Grid A"
    evidence = {}
    light_clients = []
    os.chdir(CHECKOUT)

    def launch(stack, command, filename, **kwargs):
        stream = stack.enter_context((output / filename).open("x"))
        process = subprocess.Popen(command, stdout=stream, stderr=subprocess.STDOUT, text=True, **kwargs)
        stack.callback(stop, process)
        return process

    def wait_for(predicate, reason, timeout=15):
        return g["wait_for"](predicate, reason, timeout)

    def clock(side):
        g["select"](side)
        return [json.loads(line.split("[race-clock] ", 1)[1]) for line in g["js"](
            "return (window.previewLog||[]).filter(l=>l.includes('[race-clock] {'))")]

    def active(side):
        rows = [r for r in clock(side) if r["reason"] == 0 and r["window"]["validRealSeconds"] > 0]
        return [r["ticks"] for r in rows[-2:]] if len(rows) >= 2 and rows[-1]["ticks"] > rows[-2]["ticks"] else None

    def phase(name):
        print("[18a]", name, flush=True)
        with (output / "timeline.log").open("a") as stream:
            print(time.time(), name, file=stream)

    def native_commands():
        return [(int(tick), [int(word, 16) & 0xffff for word in words.split(",")])
                for tick, words in re.findall(r"\[ipx17b-consumed\] tick=(\d+) cursor=\d+ rows=([a-f0-9,]+)", host())]

    def browser_logs():
        traces = {}
        for side in ("client1", "guest1"):
            g["select"](side)
            traces[side] = "\n".join(g["dataset"]()["log"])
        return traces

    def lobby_roster():
        lights = {machine: log_text(output / f"Bot{machine}.log") for machine in range(2, args.players)}
        nodes = {side: g["identities"][side]["node"] for side in ("client1", "guest1")}
        return native_lobby(host(), browser_logs(), nodes, lights, args.players)

    def room_status(side):
        g["select"](side)
        return g["js"]("return document.querySelector('#room-status').textContent")

    def native_capture():
        g["reveal_canvas"]()
        screenshot = g["pic"]()
        x, y, width, height, viewport_width, viewport_height = g["js"]("""
            const r=document.querySelector('#canvas').getBoundingClientRect();
            return [r.x,r.y,r.width,r.height,innerWidth,innerHeight];""")
        dimensions = subprocess.check_output(
            ["/usr/bin/sips", "-g", "pixelWidth", "-g", "pixelHeight", str(screenshot)], text=True)
        pixel_width, pixel_height = (int(re.search(rf"{key}: (\d+)", dimensions)[1])
                                    for key in ("pixelWidth", "pixelHeight"))
        left = max(0, round(x * pixel_width / viewport_width))
        top = max(0, round(y * pixel_height / viewport_height))
        right = min(pixel_width, round((x + width) * pixel_width / viewport_width))
        bottom = min(pixel_height, round((y + height) * pixel_height / viewport_height))
        crop = g["temp"] / "native-canvas.png"
        subprocess.run(["/usr/bin/sips", "--cropToHeightWidth", str(bottom - top), str(right - left),
                        "--cropOffset", str(top), str(left), str(screenshot), "--out", str(crop)],
                       check=True, stdout=subprocess.DEVNULL)
        bounds = [left * viewport_width / pixel_width, top * viewport_height / pixel_height,
                  (right - left) * viewport_width / pixel_width, (bottom - top) * viewport_height / pixel_height]
        return crop, bounds

    def native_screen():
        crop, _ = native_capture()
        return subprocess.check_output([g["OCR"], str(crop)], text=True).lower()

    def native_menu_rows():
        crop, (left, top, width, height) = native_capture()
        rows = json.loads(subprocess.check_output([str(LAB / "native-menu-lines"), str(crop)]))
        for row in rows:
            row["point"] = (round(left + width * row["x"]), round(top + height * row["y"]))
        return rows

    def test_native_name():
        g["open_discovery"]("client1", "Player2")
        g["windowed"]("client1")
        assert g["js"]("return !document.querySelector('#room-name-dialog')")
        g["expect"]([("games available", "create game", "refresh game list")], 12)
        if args.options_control_create:
            name = room.lower().encode("ascii").ljust(12, b"\0")
            g["call"]("/execute/sync", {"script": "Module.createNativeIpxRoom(...arguments);",
                                      "args": list(struct.unpack("<III", name))})
            evidence["nativeName"] = "control without opening the EA dialog"
            wait_for(lambda: '"event":"room-create-request"' in log_text(relay_log),
                     "Control Create reaches the named room service", 12)
        for typed, confirm in (() if args.options_control_create else (("Canceltest", False), (room, True))):
            g["choose_create"]()
            for _ in range(10):
                g["key"]("backspace", .04)
            for character in typed.lower():
                g["key"](character, .04)
            g["expect"]([("enter game name", typed.lower())], 8)
            g["snapshot"]("native-name-" + ("confirm" if confirm else "cancel"))
            if confirm:
                for _ in range(4):
                    if '"event":"room-create-request"' in log_text(relay_log):
                        break
                    if "enter game name" not in native_screen():
                        break
                    g["do"](["focus"])
                    g["key"]("enter", .34)
                wait_for(lambda: '"event":"room-create-request"' in log_text(relay_log),
                         "Native confirmation reaches the named room service", 12)
            else:
                buttons = {"ok": (.463, .58), "cancel": (.55, .58)}
                focus = []
                for key in ("right", "left", "down", "up"):
                    g["key"](key)
                    focus.append(g["gold_selection"](buttons))
                    if focus[-1] == "cancel":
                        break
                evidence["nativeNameCancelFocus"] = focus
                assert focus[-1] == "cancel", focus
                g["snapshot"]("native-name-cancel-selected")
                g["key"]("enter")
                wait_for(lambda: "enter game name" not in native_screen(), "Native name dialog closes", 8)
                g["snapshot"]("native-name-cancelled")
                assert not host_log.exists()
                assert '"event":"room-create-request"' not in log_text(relay_log)
                evidence["nativeNameCancelled"] = True
        requests = [row for row in map(json.loads, log_text(relay_log).splitlines())
                    if row.get("event") == "room-create-request"]
        assert len(requests) == 1 and requests[0]["room"].casefold() == room.casefold(), requests
        evidence["nativeNameConfirmed"] = requests[0]
        wait_for(lambda: "slot0Machine=1" in host() and g["js"](
            "return (window.previewLog||[]).some(line=>line.includes('[ipx17d-auto-join]'))"),
            "Native auto-Join publishes creator in row 0", 30)
        g["fit_window"]()
        g["snapshot"]("native-name-creator-row0")
        lobby_shows("client1", "multiplayer", "class restriction", "ready to race")
        return requests[0]["room"]

    def lobby_shows(side, *labels):
        g["windowed"](side)

        def shows():
            screen = native_screen()
            return all(label in screen for label in labels)

        wait_for(shows, side + " native lobby " + ", ".join(labels), 12)

    def native_dispatch():
        return g["js"]("return (window.previewLog||[]).filter(line=>line.includes('[ipx18b-native-control]'))")

    def open_native_control(widget, direction):
        for _ in range(12):
            first = len(native_dispatch())
            # Right is handled by the stock list and does not activate the
            # native race button. The dispatch witness identifies the focus.
            g["key"]("right")
            dispatched = native_dispatch()[first:]
            evidence.setdefault("nativeMenuDispatch", []).extend(dispatched)
            if any(f"widget={widget} " in line for line in dispatched):
                return
            g["key"](direction)
        raise AssertionError("No keyboard dispatch for " + widget)

    def open_native_mode():
        for _ in range(16):
            first = len(native_dispatch())
            # Down traverses the native focus chain without opening the
            # adjacent car and circuit lists, as Right can do.
            g["key"]("down")
            dispatched = native_dispatch()[first:]
            evidence.setdefault("nativeModeNavigation", []).extend(dispatched)
            if any("widget=Mode key=5000 " in line for line in dispatched):
                g["key"]("up")
                first = len(native_dispatch())
                g["key"]("right")
                wait_for(lambda: any("widget=Mode key=4d00 " in line
                                     for line in native_dispatch()[first:]),
                         "Native mode picker receives Right", 3)
                return
        raise AssertionError("Mode not reached in the native Down focus chain")

    def test_native_room_options():
        def settings_value(label):
            return native_setting_value(native_menu_rows(), label)

        def focus_native_widget(widget):
            for _ in range(16):
                first = len(native_dispatch())
                g["key"]("down")
                if any(f"widget={widget} key=5000 " in line for line in native_dispatch()[first:]):
                    g["key"]("up")
                    return
            raise AssertionError("Native focus never reached " + widget)

        def accepted(op):
            operations = range(34, 40) if op == 34 else (op,)
            return next((match.group() for match in re.finditer(
                r"op=(\d+) id=\d+ requested=\d+ result=(\d+)\b", host())
                if int(match[1]) in operations and int(match[2]) >= 128), None)

        for widget, label, op in (("Opponent", "opponent car", 33), ("Class", "class restriction", 32),
                                   ("Assists", "driving assist", 34)):
            phase("Creator checks native " + label)
            for side in ("client1", "guest1"):
                lobby_shows(side, label, "player car")
            previous = wait_for(lambda: settings_value(label), "Original room value " + label)
            g["windowed"]("client1")
            focus_native_widget(widget)
            if widget == "Opponent":
                g["key"]("right")
                if not accepted(op):
                    g["key"]("enter")
                    wait_for(lambda: "select" in native_screen(), "Native opponent list")
                    g["key"]("down")
                    g["key"]("enter")
            elif widget == "Assists":
                g["key"]("enter")
                wait_for(lambda: "braking" in native_screen(), "Native Driving Assists")
                focus_native_widget("AssistOption")
                g["key"]("enter")
            else:
                g["key"]("enter")
            wait_for(lambda: accepted(op), f"HOST accepts {label}")
            if widget == "Assists":
                g["key"]("escape")
            lobby_shows("client1", label, "player car")
            after = wait_for(lambda: (value if (value := settings_value(label)) != previous else None),
                             f"Creator shows new {label}")
            g["snapshot"]("creator-option-" + str(op))
            lobby_shows("guest1", label, "player car")
            wait_for(lambda: settings_value(label) == after, f"Guest sees {label}={after}")
            g["snapshot"]("guest-option-" + str(op))
            evidence.setdefault("nativeRoomOptions", {})[label] = [previous, after]

    def select_native_track(current, requested, ordinal):
        phase("Creator selects track " + requested + " in the native lobby")
        lobby_shows("client1", current, "player car")
        open_native_control("Location", "down")
        # Right on the Location button focuses the paired stock cascade.
        g["key"]("enter")
        wait_for(lambda: "select location" in native_screen(), "Native Location list", 8)
        tag = requested.replace(" ", "-")
        g["snapshot"]("client1-native-location-" + tag)
        g["key"]("down" if ordinal else "up")
        g["key"]("enter")
        wait_for(lambda: re.search(
            rf"op=3 id=\d+ requested={ordinal} result={128 + ordinal}\b", host()),
            "Native HOST commits " + requested)
        for side in ("client1", "guest1"):
            lobby_shows(side, requested, "player car")
            g["snapshot"](f"{side}-native-{tag}")

    def native_settings():
        for side in ("client1", "guest1"):
            lobby_shows(side, "hometown", "single race")
            assert g["js"]("return !document.querySelector('#room-track,#room-mode,#room-start')")
        # The guest uses the same keyboard navigation. Neither the picker
        # nor the Location submenu should become available to that identity.
        g["windowed"]("guest1")
        assert room_status("guest1") == "Only the room creator can change settings."
        for _ in range(7):
            g["key"]("right")
            g["key"]("down")
        screen = native_screen()
        assert "select location" not in screen and "hot pursuit" not in screen
        if "select car" in screen:
            g["key"]("escape")
            wait_for(lambda: "select car" not in native_screen(), "Guest closes native car list", 6)
        lobby_shows("guest1", "hometown", "player car")
        assert not re.search(r"op=[234] id=", host())
        evidence["guestNativeSettingsLocked"] = True
        g["snapshot"]("guest1-native-settings-locked")

        select_native_track("hometown", "redrock ridge", 1)
        select_native_track("redrock ridge", "hometown", 0)

        phase("Creator selects mode Hot Pursuit in the native lobby")
        g["windowed"]("client1")
        open_native_mode()
        g["snapshot"]("client1-native-mode-picker")

        def mode_committed():
            return re.search(r"op=2 id=\d+ requested=3 result=131\b", host())

        wait_for(lambda: mode_committed() or "hot pursuit" in native_screen(),
                 "Native mode picker response", 6)
        if not mode_committed():
            g["key"]("down")
            g["key"]("enter")
            wait_for(mode_committed, "Native HOST commits Hot Pursuit")
        for side in ("client1", "guest1"):
            lobby_shows(side, "hometown", "hot pursuit")
            g["snapshot"](side + "-native-hot-pursuit")

    def choose_interceptor(side, model):
        g["windowed"](side)
        lobby = ("player car", "class restriction", "ready to race")

        def shows(labels):
            screen = native_screen()
            return all(label in screen for label in labels)

        wait_for(lambda: shows(lobby), side + " native lobby")
        entries = [row for row in native_menu_rows() if row["x"] < .33 and row["y"] > .22
                   and row["text"].lower().strip(". ") == "player car"]
        assert len(entries) == 1, (side, entries)
        selector = ("player car", "transmission", "car compare")
        controls = {"class": (.10, .33), "car": (.10, .405), "track": (.10, .48),
                    "opponents": (.10, .55), "assists": (.10, .62), "name": (.10, .69),
                    "back": (.10, .97), "ready": (.55, .93), "options": (.74, .93), "exit": (.91, .93)}
        x, y = entries[0]["point"]
        target = g["call"]("/execute/sync", {
            "script": "return document.elementFromPoint(arguments[0], arguments[1])?.id",
            "args": [x, y],
        })
        assert target == "canvas", (side, target, x, y)
        g["call"]("/actions", {"actions": [{"type": "pointer", "id": side + "-menu-mouse",
            "parameters": {"pointerType": "mouse"}, "actions": [
                {"type": "pointerMove", "origin": "viewport", "x": x + 24, "y": y + 12, "duration": 100},
                {"type": "pointerMove", "origin": "viewport", "x": x, "y": y, "duration": 100},
                {"type": "pointerDown", "button": 0}, {"type": "pause", "duration": 120},
                {"type": "pointerUp", "button": 0}]}]})
        g["snapshot"](side + "-player-car-focus")
        if not shows(selector):
            history = []
            for _ in range(20 if args.native_lobby else 12):
                focus = g["gold_selection"](controls)
                history.append(focus)
                if focus == "car":
                    break
                if args.native_lobby:
                    g["key"]("down")
                else:
                    g["key"]("down" if focus in ("list", "class", "back") else "up")
            evidence[side + "PlayerCarFocus"] = history
            assert history[-1] == "car", (side, history)
            g["key"]("enter")
            try:
                wait_for(lambda: shows(selector), side + " native Player Car menu", 8)
            except AssertionError:
                g["snapshot"](side + "-player-car-open-failure")
                raise
        g["snapshot"](side + "-player-car-screen")
        g["key"]("up")
        g["snapshot"](side + "-player-car-up-focus")
        g["key"]("enter")
        g["snapshot"](side + "-player-car-list")
        previous = ""
        unchanged = 0
        for _ in range(35):
            names = [row for row in native_menu_rows() if row["y"] < .70 and row["x"] < .60]
            match = next((row for row in names if model in row["text"].lower()), None)
            if match:
                g["click"](*match["point"])
                g["key"]("enter")
                g["snapshot"](side + "-native-interceptor-selection")
                g["key"]("escape")
                g["expect"]([(*lobby, model)], 8)
                return
            listing = "|".join(row["text"] for row in names)
            unchanged = unchanged + 1 if listing == previous else 0
            if unchanged == 11:
                break
            previous = listing
            g["key"]("down")
        g["snapshot"](side + "-interceptor-not-found")
        raise RuntimeError(f"{side} did not select {model}; inspect native Player Car and list captures")

    with ExitStack() as stack:
        relay = launch(stack, [NODE, "tests/netipx8d_preview.cjs", "control"], "relay.log", env=environment)
        served = verify_http(f"http://127.0.0.1:{PORT}/build-info.json", relay)
        assert served["id"] == manifest["id"] and served["netIpx1"]["namedRooms"]
        driver = launch(stack, ["/usr/bin/safaridriver", "-p", str(DRIVER)], "driver.log")
        verify_http(f"http://127.0.0.1:{DRIVER}/status", driver)
        harness = CHECKOUT / "tests/netipx17a_safari_lobby.py"
        sys.path.insert(0, str(harness.parent))
        sys.argv = [str(harness), str(output), "--two-named-rooms", "--on-demand",
                    "--expanded-players", str(args.players)]
        if not args.lobby_only:
            sys.argv.append("--active-race")
        g = {"__file__": str(harness), "__name__": "grid_trial"}
        exec(compile(harness.read_text().split("\nnew_session()\n", 1)[0], str(harness), "exec"), g)
        start_sent = False
        end_requested = False

        def end_race():
            nonlocal end_requested
            g["windowed"]("client1")
            if not g["js"]("return !!document.querySelector('#room-end:not([hidden])')"):
                return False
            phase("Deliberate global End")
            if "paused" not in g["screen"]():
                g["key"]("escape")
            g["expect"]([("paused", "continue")], 14)
            g["element_click"]("#room-end")
            g["element_click"]("#room-end")
            end_requested = True
            for side in ("client1", "guest1"):
                g["windowed"](side)
                g["expect"]([("one player", "connect players", "options")], 18)
                g["snapshot"](side + "-game-setup")
            wait_for(lambda: '"event":"room-host-exit","status":0,"signal":null' in log_text(relay_log),
                     "Native autonomous room close", 18)
            phase("Native room close verified")
            return True

        try:
            g["new_session"]()
            g["windows"]["client1"] = g["windows"].pop("host")
            phase("Create named room")
            if args.native_name:
                room = test_native_name()
            else:
                g["create_named_lobby"]("client1", "Player2", room, 1)
            for machine in range(2, args.players):
                filename = f"Bot{machine}.log"
                light = launch(stack, [NODE, "tests/netipx8d_client.cjs", f"Bot{machine}", str(PORT),
                                       str(args.players)], filename, stdin=subprocess.PIPE,
                               env={**environment, "NFS_IPX17B_PLAYERS": str(args.players)})
                light_clients.append(light)
                wait_for(lambda: '"event":"join"' in log_text(output / filename)
                         or light.poll() is not None, f"light client {machine} Join", 12)
                assert light.poll() is None, log_text(output / filename)[-600:]
            phase("Last Safari Join")
            g["join_named_lobby"]("guest1", "Player4", room)
            evidence["identities"] = g["identities"]
            assert evidence["identities"]["guest1"]["node"] != evidence["identities"]["client1"]["node"]
            evidence["nativeRoster"] = wait_for(lobby_roster, "Native HOST, Safari and light client roster")
            if args.native_name:
                if args.native_options:
                    test_native_room_options()
                assert "[ipx17a-start-result]" not in host()
                if args.options_control_create:
                    phase("Control room options verified with guest in lobby")
                else:
                    phase("Native Create cancel and confirm verified with guest in lobby")
                return
            g["windowed"]("client1")
            if args.native_lobby:
                native_settings()
            else:
                assert g["js"]("const t=document.querySelector('#room-track');t.value='0';"
                               "t.dispatchEvent(new Event('change'));return true;")
                wait_for(lambda: "requested=0 result=128" in host(), "Hometown configuration")
            if args.pursuit:
                if not args.native_lobby:
                    assert g["js"]("const t=document.querySelector('#room-mode');t.value='3';"
                                   "t.dispatchEvent(new Event('change'));return true;")
                    wait_for(lambda: "requested=3 result=131" in host(), "Hot Pursuit configuration")
                evidence["normalCarDenials"] = {}
                for side in ("client1", "guest1"):
                    def prompt():
                        text = room_status(side)
                        return text if "choose an interceptor" in text else None
                    evidence["normalCarDenials"][side] = wait_for(prompt, side + " interceptor requirement")
                g["select"]("client1")
                assert ("start race" not in native_screen() if args.native_lobby
                        else g["js"]("return document.querySelector('#room-start').disabled"))
                # A clean MEMFS menu exposes Pursuit Corvette. The other
                # interceptors are locked bonus choices in the native list.
                model = "pursuit corvette"
                choose_interceptor("client1", model)
                def guest_car_denial():
                    text = room_status("client1")
                    return text if "Each player must choose" in text else None
                evidence["guestCarDenial"] = wait_for(guest_car_denial, "Guest still lacks interceptor")
                g["select"]("client1")
                assert ("start race" not in native_screen() if args.native_lobby
                        else g["js"]("return document.querySelector('#room-start').disabled"))
                choose_interceptor("guest1", model)

                def read_lobby_models():
                    rows = [row for row in native_menu_rows() if row["x"] > .51 and .26 < row["y"] < .48]
                    models = [row for row in rows if model in row["text"].lower()]
                    names = [row for row in rows if re.search(r"player\s*[24]", row["text"], re.I)]
                    if len(models) != 2 or len(names) != 2:
                        return None
                    for pilot in ("player2", "player4"):
                        named = next((row for row in names if pilot in row["text"].lower().replace(" ", "")), None)
                        if not named or sum(abs(row["y"] - named["y"]) < .014 for row in models) != 1:
                            return None
                    return {"models": models, "names": names}

                for side in ("client1", "guest1"):
                    g["windowed"](side)
                    evidence[side + "LobbyModels"] = wait_for(read_lobby_models, side + " interceptor roster")
                    g["snapshot"](side + "-pursuit-lobby-models")
            for side in ("client1", "guest1"):
                g["windowed"](side)
                g["choose_lobby_action"]()
            for light in light_clients:
                light.stdin.write("ready\n")
                light.stdin.flush()
            g["windowed"]("client1")
            if args.native_lobby:
                wait_for(lambda: room_status("client1") == "Ready to start.", "HOST grants Start")
                lobby_shows("guest1", "ready to race", "hot pursuit")
                assert "start race" not in native_screen()
                g["snapshot"]("guest1-native-ready")
                lobby_shows("client1", "start race", "hot pursuit")
                g["snapshot"]("client1-native-start")
            else:
                wait_for(lambda: g["js"]("return !document.querySelector('#room-start').disabled"), "Creator Start")
            if args.lobby_only:
                evidence["readyStatus"] = room_status("client1")
                assert "[ipx17a-start-result]" not in host()
                phase("Native roster published and all players ready; stop before Start")
                return
            phase("Start")
            start_sent = True
            if args.native_lobby:
                g["choose_lobby_action"]()
            else:
                g["element_click"]("#room-start")
            for side in ("client1", "guest1"):
                evidence[side + "Go"] = wait_for(lambda: active(side), side + " GO", 72)
            phase("Both Safari advance after GO")
            assert re.search(r"\[ipx17d-traffic-world\].*humans=%d .*traffic=0 " % args.players, host())
            if args.native_lobby:
                requests = re.findall(r"\[ipx17a-room-control\] node=([0-9a-f]+) op=4 id=\d+ "
                                      r"requested=0 result=(\d+)", host())
                assert requests == [(evidence["identities"]["client1"]["node"], "5")], requests
                active_world = next(line for line in host().splitlines()
                                    if re.search(r"\[ipx17d-traffic-world\].*traffic=0 .*track=0 mode=3\b", line))
                evidence["nativeStart"] = {"requests": requests, "world": active_world}
            traces = browser_logs()
            if not args.pursuit:
                expected = placement_rows(host()).get(0, {})
                assert len(expected) == args.players, expected
                assert set(row[0] for row in expected.values()) == set(range(args.players)), expected
                for side, machine in (("client1", 1), ("guest1", args.players)):
                    observed = placement_rows(traces[side]).get(machine, {})
                    assert observed == expected, (side, expected, observed)
                slots = {row[0]:row[1:] for row in expected.values()}
                evidence["hometownClearance"] = clearance(slots)
                evidence["grid"] = expected
                bound = next(entry["node"] for entry in map(json.loads, relay_log.read_text().splitlines())
                             if entry["event"] == "room-host-bound")
                slots_by_row = [expected[row][0] for row in range(args.players)]
                evidence["gridWireRecipients"] = wait_for(lambda: wire_grid(relay_log, bound, slots_by_row),
                                                           "Native type 5 permutation")
            else:
                evidence["roles"] = {side: [line for line in text.splitlines() if "[ipx18a-pursuit-placement]" in line]
                                     for side,text in {"HOST":host(), **traces}.items()}
                role_pattern = re.compile(r"localRow=(-?\d+) row=\d+ worldIndex=(\d+) model=(\d+) "
                                          r"configFlags=([0-9a-f]+) worldFlags=([0-9a-f]+) "
                                          r"segment=\d+ policeHumans=(\d+)")
                selected = {int(slot): int(model) for slot, model in re.findall(
                    r"\[ipx18a-interceptor\].*slot=(\d+) model=(\d+) police=1", host())}
                assert set(selected) == {0, 1}, selected
                roles = {}
                for side, local in (("HOST", -1), ("client1", 0), ("guest1", 1)):
                    roles[side] = {int(index): int(model) for row, index, model, config, world, police in role_pattern.findall(
                        "\n".join(evidence["roles"][side]))
                        if int(row) == local and int(police) == 2 and
                        int(config, 16) & 9 == 9 and int(world, 16) & 0x24 == 0x24}
                evidence["nativePoliceRoleConfirmed"] = all(roles[side] == selected for side in roles)
                for side in ("client1", "guest1"):
                    g["windowed"](side)
                    g["snapshot"](side + "-pursuit-hud")
            control_checks = () if args.native_lobby else (
                ("guest1", args.players - 1, "left"), ("client1", 0, "right"))
            for side,slot,direction in control_checks:
                g["windowed"](side)
                assert g["js"]("return !document.hidden && document.hasFocus() && document.activeElement.id==='canvas'")
                before = native_commands()[-1][0]
                g["action_sequence"]([("up",680,450),(direction,520,450)])
                def input_rows():
                    rows = [(tick,values) for tick,values in native_commands() if tick > before]
                    expected = [0xff00,0,128 if direction=="left" else 127,0]
                    observed = [values[slot] for _,values in rows]
                    if observed[:4] != expected:
                        return None
                    assert all(all(value == 0 for i,value in enumerate(values) if i != slot) for _,values in rows)
                    return rows
                evidence[side + "Commands"] = wait_for(input_rows, f"Native command sequence slot {slot}", 10)
            assert end_race(), "Creator lost End after reaching GO"
            if args.pursuit:
                assert evidence["nativePoliceRoleConfirmed"], f"Two native human police roles not observed: {roles}"
                phase("Two native police roles witnessed; HUD and pursuit target require observation review")
        except BaseException:
            (output / "first-failure.txt").write_text(traceback.format_exc())
            if args.native_lobby or args.native_name:
                try:
                    g["snapshot"]("first-native-lobby-failure")
                except Exception:
                    pass
            if start_sent and not end_requested:
                try:
                    evidence["endAfterFailure"] = end_race()
                except Exception:
                    (output / "end-failure.txt").write_text(traceback.format_exc())
            raise
        finally:
            for side in ("client1","guest1"):
                if side in g["windows"]:
                    try:
                        g["select"](side)
                        (output / "safari" / (side + "-browser.log")).write_text("\n".join(g["dataset"]()["log"]) + "\n")
                    except Exception as error:
                        print(f"Evidence capture {side}: {error}", flush=True)
            (output / "results.json").write_text(json.dumps(evidence, indent=2) + "\n")
            if g.get("base"):
                g["call"]("", method="DELETE")


if __name__ == "__main__":
    main()
