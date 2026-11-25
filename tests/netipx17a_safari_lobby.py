"""Use two real Safari clients to exercise the slotless HOST lobby."""

import json
import os
from pathlib import Path
import sys
from urllib.error import HTTPError
from urllib.request import urlopen
from netipx8c_quit import confirm_client_game_setup, confirm_main_menu


checkout = Path(__file__).resolve().parents[1]
mixed = '--mixed-safari' in sys.argv
on_demand = '--on-demand' in sys.argv
named_create_only = '--named-create-only' in sys.argv
two_named_rooms = '--two-named-rooms' in sys.argv
named_room_race = '--named-room-race' in sys.argv
named_room_quit = '--named-room-quit' in sys.argv
lobby_grace = '--lobby-grace' in sys.argv
fresh_reconnect = '--fresh-reconnect' in sys.argv
leave_only = '--leave-only' in sys.argv
creator_control = '--creator-control' in sys.argv
creator_track_one = '--creator-track-one' in sys.argv
creator_hot_pursuit = '--creator-hot-pursuit' in sys.argv
last_race_quit = '--last-race-quit' in sys.argv
room_end = '--room-race-end' in sys.argv
room_quit = '--room-race-quit' in sys.argv
expanded_players = int(sys.argv[sys.argv.index('--expanded-players') + 1]) if '--expanded-players' in sys.argv else None
players = expanded_players or 9
test_port = 8067 if expanded_players else 8064 if mixed or lobby_grace else 8065 if last_race_quit else 8063
ipx_path = 'ipx17b' if expanded_players else 'ipx17a' if mixed or lobby_grace else 'ipx9'
active_test = '--active-race' in sys.argv
quit_only = '--quit-only' in sys.argv
runner = Path(__file__).with_name('dedicated-ipx') / 'safari_helpers.py'
safari_helpers_dir = runner.parent
exec(compile(runner.read_text(), str(runner), 'exec'))

webdriver_request = req


def req(path, body=None, method=None):
    try:
        return webdriver_request(path, body, method)
    except HTTPError as error:
        response = error.read(1024).decode('utf-8', errors='replace')
        print(f'[webdriver-error] code={error.code} command={path.rsplit("/", 1)[-1]} body={response}', flush=True)
        raise


ROOT = Path(sys.argv[1]).resolve() / 'safari'
ROOT.mkdir()
DRIVER = 'http://127.0.0.1:4474'
url = f'http://127.0.0.1:{test_port}/nfs3hp.html'
if active_test or named_room_race or named_room_quit:
    url += '?inputAudit=1&stutterAudit=1'
with urlopen(f'http://127.0.0.1:{test_port}/build-info.json', timeout=5) as response:
    manifest = json.load(response)
assert manifest['storage'] == 'temporary-MEMFS-only' and manifest['storageRoot'] is None
assert manifest['netIpx1']['url'] == f'ws://127.0.0.1:{test_port}/netipx1/{ipx_path}'
bid = manifest['id']
save('manifest', manifest)


def open_discovery(side, name):
    open_ready(side)
    save(side + '-identity', identities[side])
    named = named_create_only or two_named_rooms or named_room_quit
    if named:
        assert js(r"""const path='/game/nfs3.ini';
            const source=Module.FS.readFile(path,{encoding:'utf8'});
            if ((source.match(/^NoMovies=0(?=\r?$)/gm)||[]).length!==1) return false;
            const edited=source.replace(/^NoMovies=0(?=\r?$)/m,'NoMovies=1');
            Module.FS.writeFile(path,edited);
            return Module.FS.readFile(path,{encoding:'utf8'})===edited;""")
    do(['start-dom'])
    time.sleep(5)
    fit_window()
    if not named:
        key('enter')
    expect([('one player', 'connect players')], 35)
    lobby_discovery(side, name)


def join_lobby(side, name):
    open_discovery(side, name)
    choose_native_join(side, name)


def lobby_discovery(side, name):
    choose_connect()
    menu = ('connect players', 'network (ipx)', 'serial')
    setup = expect([('your name',), menu])
    if not all(part in setup for part in menu):
        key('backspace')
        key(name[-1])
        for _ in range(3):
            key('enter')
            observed = expect([('your name',), menu])
            if all(part in observed for part in menu):
                break
        else:
            raise RuntimeError('native name confirmation remained open')
    provider = expect([menu])
    if 'network (tcp' in provider:
        raise RuntimeError('test expected the default IPX provider')
    key('down')
    snapshot(side + '-ipx-provider')
    key('enter')


def choose_native_join(side, name):
    expect([('games available', 'create game'), ('join game', 'refresh game list')], 12)
    time.sleep(3.6)
    try:
        expect([('games available', 'player1')], 10)
    except RuntimeError:
        snapshot(side + '-before-native-refresh')
        point = js("""const r=document.querySelector('#canvas').getBoundingClientRect();
                     return [Math.round(r.x + r.width*.105), Math.round(r.y + r.height*.621)];""")
        click(*point)
        expect([('games available', 'player1')], 12)
    snapshot(side + '-discovery')
    for _ in range(12):
        selected = gold_selection()
        if selected == 'join':
            break
        key({'options': 'left', 'exit': 'left', 'back': 'left', 'list': 'left',
             'create': 'down', 'refresh': 'up'}[selected])
        time.sleep(.2)
    else:
        raise RuntimeError('native Join control unavailable')
    key('enter')
    expect([('multiplayer', 'ready to race') if mixed else ('multiplayer', 'ready to race', name.lower())], 18)
    snapshot(side + '-joined')


def leave_native_lobby(side, label):
    windowed(side)
    expect([('multiplayer', 'ready to race')], 8)
    for _ in range(18):
        state = lobby_control()
        if state == 'back':
            snapshot(label + '-back-selected')
            key('enter')
            break
        key('left' if state in ('race', 'options', 'exit') else 'down')
    else:
        raise RuntimeError('native lobby Back control unavailable')
    listing = ('games available', 'refresh game list')
    setup = ('one player', 'two players', 'connect players')
    provider = ('network (ipx)', 'serial')
    confirmation = {'yes': (.455, .538), 'no': (.55, .538)}
    deadline = time.monotonic() + 8
    while time.monotonic() < deadline:
        shown = screen()
        if any(all(text in shown for text in menu) for menu in (listing, setup, provider)):
            break
        selected = gold_selection(confirmation)
        if selected == 'no':
            key('left')
        elif selected == 'yes':
            snapshot(label + '-confirm')
            key('enter')
            shown = expect([listing, setup, provider], 10)
            break
        time.sleep(.18)
    else:
        raise RuntimeError('native lobby Disconnect confirmation unavailable')
    snapshot(label + '-left')
    return shown


def exercise_lobby_grace():
    host_log = ROOT.parent / 'host.log'

    def host_state(marker, count, timeout):
        deadline = time.monotonic() + timeout
        while time.monotonic() < deadline:
            trace = host_log.read_text()
            if trace.count('[ipx17a-room] ' + marker) == count:
                return
            if '[headless-blocked]' in trace:
                break
            time.sleep(.18)
        raise RuntimeError(f'missing native room state {marker} number {count}')


    join_lobby('client1', 'Player2')
    host_state('occupied', 1, 5)
    if creator_control:
        join_lobby('client2', 'Player3')
        verify_creator_options()
        leave_native_lobby('client2', 'guest')
        leave_native_lobby('client1', 'creator')
        host_state('vacant', 1, 10)
        host_state('closed', 1, 26)
        return
    if fresh_reconnect:
        open_discovery('client2', 'Player3')
        expect([('games available', 'player1')], 12)
        snapshot('fresh-before-vacancy')
    shown = leave('client1', 'first')
    host_state('vacant', 1, 5)
    if leave_only:
        host_state('closed', 1, 26)
        assert call('/window') == identities['client1']['context']
        save('grace-safari', {'initial': identities['client1'], 'nativeJoins': 1, 'nativeLeaves': 1})
        return
    side, name = ('client2', 'Player3') if fresh_reconnect else ('client1', 'Player2')
    if fresh_reconnect:
        windowed(side)
    elif 'one player' in shown:
        lobby_discovery(side + '-reconnect', name)
    elif 'network (ipx)' in shown:
        key('down')
        key('enter')
    choose_native_join(side + '-reconnect', name)
    host_state('occupied', 2, 5)
    leave_native_lobby(side, 'second')
    host_state('vacant', 2, 5)
    host_state('closed', 1, 26)
    assert call('/window') == identities[side]['context']
    save('grace-safari', {'initial': identities['client1'], 'later': identities[side],
                          'freshIPXIdentity': fresh_reconnect, 'nativeJoins': 2, 'nativeLeaves': 2})


def verify_creator_options(host_log=None):
    host_log = host_log or ROOT.parent / 'host.log'
    identities_seen = {side: info['node'] for side, info in identities.items()}
    assert len(set(identities_seen.values())) == 2, identities_seen

    def room_js(script, *args):
        return call('/execute/sync', {'script': script, 'args': list(args)})

    def until(predicate, message, seconds=8):
        deadline = time.monotonic() + seconds
        while time.monotonic() < deadline:
            result = predicate()
            if result:
                return result
            time.sleep(.2)
        raise RuntimeError(message)

    for side, editable in [('client1', True), ('client2', False)]:
        windowed(side)
        until(lambda: room_js("return !document.querySelector('#room-status').closest('fieldset').hidden && "
                              "!document.querySelector('#room-mode').disabled === arguments[0]", editable),
              f'room permission missing for {side}')
        snapshot(side + '-room-controls')

    def result_for(side, op, value, previous):
        prefix = f'[ipx17a-room-control] node={identities_seen[side]} op={op} '
        return until(lambda: next((line for line in host_log.read_text()[previous:].splitlines()
                                  if line.startswith(prefix) and f' requested={value} ' in line), None),
                     f'no room response for {side} op={op} value={value}')

    results = []
    for side, op, value, accepted in [('client1', 3, 1, 129), ('client1', 2, 3, 131),
                                      ('client2', 3, 0, 1), ('client2', 2, 0, 1), ('client2', 4, 0, 1),
                                      ('client1', 2, 0, 128), ('client1', 3, 0, 128)]:
        windowed(side)
        previous = len(host_log.read_text())
        if side == 'client1':
            selector = '#room-mode' if op == 2 else '#room-track'
            assert room_js("const field=document.querySelector(arguments[0]); if(field.disabled)return false; "
                           "field.value=String(arguments[1]); field.dispatchEvent(new Event('change')); return true;",
                           selector, value)
        else:
            assert room_js('return Module.netIpxRoomRequest(arguments[0], arguments[1])', op, value)
        line = result_for(side, op, value, previous)
        assert line.endswith(f'result={accepted}'), line
        results.append(line)
        # The next native lobby poll publishes the settings through EA's type 2.
        time.sleep(.2)
    save('creator-room-control', {'nodes': identities_seen, 'decisions': results})


def native_race_quit(side, tag):
    windowed(side)
    do(['focus'])
    key('escape')
    expect([('paused', 'continue')], 8)
    for _ in range(6):
        control = pause_control()
        if control == 'quit':
            snapshot(tag + '-selected')
            key('enter')
            break
        key('down' if control == 'list' else 'right')
    else:
        raise RuntimeError(f'{side} has no native Quit control')
    player = 'CLIENT 1' if side == 'client1' else 'CLIENT 2'
    if mixed or last_race_quit or named_room_quit:
        confirm_client_game_setup(key=key, gold_selection=gold_selection,
                                  expect=expect, snapshot=snapshot, tag=tag)
        print(f'{player} confirmed native Quit to Game Setup', flush=True)
    else:
        confirm_main_menu(js=js, click=click, expect=expect, snapshot=snapshot, tag=tag)
        print(f'{player} confirmed native Quit to Main Menu', flush=True)


def select_creator_option(setting, op, value):
    windowed('client1')
    assert js(f"const field=document.querySelector('#room-{setting}'); if(field.disabled)return false; "
              f"field.value='{value}'; field.dispatchEvent(new Event('change')); return true;")
    deadline = time.monotonic() + 8
    while time.monotonic() < deadline:
        if any('[ipx17a-room-result]' in line and f'op={op} ' in line and f'selected={value}' in line
               for line in dataset()['log']):
            return
        time.sleep(.2)
    raise RuntimeError(f'HOST did not accept the creator-selected {setting}')


def start_from_creator():
    if sys.stdin.readline().strip() != 'creator-start':
        raise RuntimeError('creator Start test cancelled')
    windowed('client2')
    assert js("return document.querySelector('#room-start').disabled && Module.netIpxRoomRequest(4)")
    peer = identities['client2']['node']
    deadline = time.monotonic() + 8
    host_log = ROOT.parent / ('host-1.log' if on_demand else 'host.log')
    while time.monotonic() < deadline:
        if any(f'[ipx17a-room-control] node={peer} op=4 ' in line and line.endswith('result=1')
               for line in host_log.read_text().splitlines()):
            break
        time.sleep(.2)
    else:
        raise RuntimeError('HOST did not reject Start from the ready guest')
    windowed('client1')
    deadline = time.monotonic() + 8
    while time.monotonic() < deadline:
        if js("const s=document.querySelector('#room-start'); return !!s && !s.disabled;"):
            element_click('#room-start')
            return
        time.sleep(.2)
    raise RuntimeError('creator room Start did not become available')


def active_safari_race():
    host_log = ROOT.parent / ('host-1.log' if on_demand else 'host.log')
    active = {}
    def clock_rows():
        lines = js("""return (window.previewLog || []).filter(line => line.includes('[race-clock] {'));""")
        return [json.loads(line.split('[race-clock] ', 1)[1]) for line in lines]

    def active_clock_rows():
        return [row for row in clock_rows() if row['reason'] == 0 and row['window']['validRealSeconds'] > 0]

    deadline = time.monotonic() + 40
    while len(active) != len(participants) and time.monotonic() < deadline:
        if '[headless-blocked]' in host_log.read_text():
            break
        for side in participants.keys() - active.keys():
            select(side)
            valid = active_clock_rows()
            if len(valid) >= 2 and valid[-1]['ticks'] > valid[-2]['ticks']:
                active[side] = valid[-2:]
                snapshot(side + '-go')
        time.sleep(.35)
    save('active-gate', active)
    if active.keys() != participants.keys():
        raise RuntimeError(f'publications after GO on only {sorted(active)}')

    if room_end:
        windowed('client2')
        assert js("return document.querySelector('#room-end').hidden")
        assert js("return Module.netIpxRoomRequest(7, 0)")
        windowed('client1')
        do(['focus'])
        key('escape')
        expect([('paused', 'continue')], 8)
        snapshot('creator-native-pause')
        assert js("const button=document.querySelector('#room-end'); return !button.hidden && !button.disabled")
        element_click('#room-end')
        assert js("return document.querySelector('#room-end').textContent === 'Confirm End for everyone'")
        element_click('#room-end')
        for side in participants:
            windowed(side)
            expect([('one player', 'connect players', 'options')], 14)
            snapshot(side + '-creator-global-end')
        save('creator-global-end', {'guestRequestSent': True, 'nativeMenuConfirmed': list(participants)})
        if '--room-end-recreate' in sys.argv:
            side = 'client1'
            name = participants[side]
            windowed(side)
            deadline = time.monotonic() + 18
            while time.monotonic() < deadline:
                if js("const b=document.querySelector('#room-create'); return !b.hidden && !b.disabled"):
                    break
                time.sleep(.2)
            else:
                raise RuntimeError('The relay did not reopen Create after native End')
            relay_log = ROOT.parent / 'relay.log'
            assert '"event":"room-host-exit","status":0,"signal":null' in relay_log.read_text()
            assert not (ROOT.parent / 'host-2.log').exists()
            lobby_discovery('after-end', name)
            expect([('games available', 'create game'), ('join game', 'refresh game list')], 12)
            assert 'player1' not in screen()
            element_click('#room-create')
            fit_window()
            choose_native_join('after-end', name)
            second = ROOT.parent / 'host-2.log'
            first_join = next(line for line in second.read_text().splitlines()
                              if line.startswith('[ipx17a-first-join]'))
            assert 'machineCount=2' in first_join and 'slot0Machine=1' in first_join and 'slot1Machine=65535' in first_join
            save('recreated-after-end', {'nativeMachines': 2, 'creatorSlot': 0, 'firstHostExit': 0})
        return

    gestures = () if quit_only else (('client1', 'right'), ('client2', 'left'))
    throttle_ms = 4500 if os.environ.get('NET_IPX_17D_TRAFFIC_DRIVE') == '1' else 650
    save('race-gestures', {'throttleMsPerPlayer': throttle_ms, 'turnMsPerPlayer': 500,
                           'gestures': gestures})
    for side, turn in gestures:
        windowed(side)
        do(['focus'])
        focus = js("return {hidden:document.hidden,focused:document.hasFocus(),element:document.activeElement.id}")
        save('focus-' + side, focus)
        assert not focus['hidden'] and focus['focused'] and focus['element'] == 'canvas', (side, focus)
        audit_input('before-' + side)
        action_sequence([('up', throttle_ms, 180), (turn, 500, 250)])
        audit_input('after-' + side)

    complete = {}
    if mixed and not quit_only:
        deadline = time.monotonic() + 69
        while len(complete) != len(participants) and time.monotonic() < deadline:
            if '[headless-blocked]' in host_log.read_text():
                break
            for side in participants.keys() - complete.keys():
                select(side)
                valid = active_clock_rows()
                if valid and valid[-1]['configurationTotal']['validRealSeconds'] >= 60:
                    complete[side] = valid
            time.sleep(2)
        save('active-minute', complete)

    quitter, survivor = ('client2', 'client1') if expanded_players and players > 9 and not room_quit else ('client1', 'client2')
    native_race_quit(quitter, 'dedicated-quit')
    snapshot(quitter + '-after-quit')
    windowed(survivor)
    snapshot(survivor + '-after-peer-quit')
    if mixed or last_race_quit:
        begin = js('return performance.timeOrigin + performance.now()')
        baseline = clock_rows()[-1] if expanded_players else None
        visible_menu = screen()
        if 'paused' in visible_menu and 'continue' in visible_menu:
            do(['focus'])
            for _ in range(6):
                selected = pause_control()
                if selected == 'continue':
                    snapshot('survivor-continue-selected')
                    key('enter')
                    print(f'{survivor} requested native Continue after {quitter} quit', flush=True)
                    break
                key('down' if selected == 'list' else 'left')
            else:
                raise RuntimeError('Surviving Safari could not select native Continue')
        deadline = time.monotonic() + 16
        time_field = 'sampleMonotonicMs' if last_race_quit or expanded_players else 'previousPublicationMonotonicMs'
        while time.monotonic() < deadline:
            after = [row for row in active_clock_rows() if row[time_field] >= begin]
            if baseline and after and after[-1]['ticks'] > baseline['ticks']:
                save('survivor-after-quit', [baseline, after[-1]])
                break
            if not baseline and len(after) >= 2 and after[-1]['ticks'] > after[-2]['ticks']:
                save('survivor-after-quit', after[-2:])
                break
            time.sleep(.5)
        else:
            raise RuntimeError(f'{survivor} did not publish advancing ticks after {quitter} quit')
    if last_race_quit:
        native_race_quit('client2', 'last-race-quit')
        snapshot('client2-after-last-race-quit')
    if mixed and not quit_only and complete.keys() != participants.keys():
        raise RuntimeError(f'60 valid seconds only on {sorted(complete)}')


def open_room_name():
    # The native Games Available Create button dispatches the name panel.
    for _ in range(12):
        selected = gold_selection()
        if selected == 'create':
            key('enter')
            break
        key({'options': 'left', 'exit': 'left', 'back': 'up', 'list': 'left',
             'join': 'up', 'refresh': 'up'}[selected])
        time.sleep(.2)
    else:
        raise RuntimeError('Native Create did not become selected')
    wait_for(lambda: js("return document.querySelector('#room-name-dialog').open"), 'Native Create did not open the name dialog')


def create_named_lobby(side, pilot, room, host_number, cancel=False, from_main_menu=False):
    if from_main_menu:
        windowed(side)
        lobby_discovery(f'{side}-recreate-{host_number}', pilot)
    else:
        open_discovery(side, pilot)
    expect([('games available', 'create game'), ('join game', 'refresh game list')], 12)
    windowed(side)
    assert js("const b=document.querySelector('#room-create'); return !b.hidden && !b.disabled;")
    host_log = ROOT.parent / f'host-{host_number}.log'
    if cancel:
        open_room_name()
        assert js("return document.querySelector('#room-name').value === ''")
        element_click('#room-name-dialog button[type="button"]')
        assert not host_log.exists()
        snapshot(side + '-create-cancelled')
    open_room_name()
    element_click('#room-name')
    for char in room:
        key(char, hold=.03)
    assert js("return document.querySelector('#room-name').value") == room
    element_click('#room-name-dialog button[type="submit"]')
    fit_window()
    expect([('multiplayer', 'ready to race', pilot.lower())], 30)
    snapshot(f'{side}-auto-joined-{host_number}')
    host = host_log.read_text()
    assert 'slot0Machine=1' in host, 'The dedicated HOST did not confirm the creator in slot zero'
    assert any('[ipx17d-auto-join]' in line for line in dataset()['log'])
    save(f'{side}-named-create-{host_number}',
         {'room': room, 'pilot': pilot, 'identity': identities[side], 'manualJoin': False})


def wait_for(predicate, description, timeout=10):
    deadline = time.monotonic() + timeout
    until = predicate()
    while not until and time.monotonic() < deadline:
        time.sleep(.2)
        until = predicate()
    assert until, description
    return until


def join_named_lobby(side, pilot, room, other_room=None):
    open_discovery(side, pilot)
    expect([('games available', 'refresh game list')], 12)
    refresh = js("""const r=document.querySelector('#canvas').getBoundingClientRect();
                 return [Math.round(r.x + r.width*.105), Math.round(r.y + r.height*.621)];""")
    click(*refresh)
    rooms = {room, other_room} if other_room else {room}
    expect([('games available', *(name.lower() for name in rooms))], 15)
    snapshot(side + '-room-discovery')
    for _ in range(12):
        selected = gold_selection()
        if selected == 'join':
            break
        key({'options': 'left', 'exit': 'left', 'back': 'left', 'list': 'left',
             'create': 'down', 'refresh': 'up'}[selected])
        time.sleep(.2)
    else:
        raise RuntimeError('Native Join control did not become selected')
    key('enter')
    wait_for(lambda: js("return document.querySelector('#room-join-dialog').open"), 'Native Join did not open the room list')
    selected = call('/execute/sync', {'script': """
        const list=document.querySelector('#room-join-dialog select');
        const rooms=[...list.options].map(option=>option.textContent);
        list.selectedIndex=rooms.indexOf(arguments[0]);
        return {rooms, selected:list.selectedOptions[0]?.textContent};
        """, 'args': [room]})
    assert set(selected['rooms']) == rooms and selected['selected'] == room, selected
    snapshot(side + '-room-selected')
    element_click('#room-join-dialog button[type="submit"]')
    expect([('multiplayer', 'ready to race', pilot.lower())], 18)
    snapshot(side + '-native-joined')


def exercise_named_rooms():
    for host_number, (creator, room) in enumerate((('client1', 'Hometown A'), ('client2', 'Country B')), 1):
        create_named_lobby(creator, participants[creator], room, host_number, cancel=host_number == 1)
    join_named_lobby('guest1', participants['guest1'], 'Hometown A', 'Country B')
    join_named_lobby('guest2', participants['guest2'], 'Country B', 'Hometown A')
    assert len({entry['node'] for entry in identities.values()}) == len(participants)
    assert len({entry['context'] for entry in identities.values()}) == len(participants)
    for index in (1, 2):
        creator, guest = f'client{index}', f'guest{index}'
        other_index = 3 - index
        host_log = ROOT.parent / f'host-{index}.log'
        other_log = ROOT.parent / f'host-{other_index}.log'
        wait_for(lambda: '[ipx17a-room] occupied' in host_log.read_text() and
                 f'machine=2 node={identities[guest]["node"]}' in host_log.read_text(), 'missing native roster')
        for side in (creator, guest):
            windowed(side)
            expect([('multiplayer', 'ready to race', participants[creator].lower(), participants[guest].lower())])
            wait_for(lambda: js("return document.querySelector('#room-track').disabled") == (side == guest),
                     f'wrong creator permissions for {side}')
            node = identities[side]['node']
            other_start = len(other_log.read_text())
            if side == creator:
                assert js("""const track=document.querySelector('#room-track');
                           track.value='1'; track.dispatchEvent(new Event('change')); return true;""")
            else:
                assert js('return Module.netIpxRoomRequest(3, 0)')
            prefix = f'node={node} op=3 '
            accepted = 129 if side == creator else 1
            wait_for(lambda: any(prefix in line and line.endswith(f'result={accepted}')
                                 for line in host_log.read_text().splitlines()), f'missing room decision for {side}')
            assert prefix not in other_log.read_text()[other_start:], f'room operation leaked from {side}'
    save('two-room-lobbies', {'identities': identities, 'roomA': ['client1', 'guest1'],
                             'roomB': ['client2', 'guest2'], 'independentSettings': True})
    if named_room_race:
        exercise_named_room_end()


def start_named_race():
    host_log = ROOT.parent / 'host-1.log'
    windowed('client1')
    assert js("""const track=document.querySelector('#room-track');
               track.value='0'; track.dispatchEvent(new Event('change')); return true;""")
    wait_for(lambda: 'op=3 ' in host_log.read_text() and 'requested=0 result=128' in host_log.read_text(),
             'Hometown was not restored')
    for side in ('client1', 'guest1'):
        windowed(side)
        choose_lobby_action()
        snapshot(side + '-ready-in-a')
    windowed('client1')
    wait_for(lambda: js("return !document.querySelector('#room-start').disabled"), 'Creator Start stayed disabled')
    element_click('#room-start')
    active = {}
    deadline = time.monotonic() + 60
    while len(active) < 2 and time.monotonic() < deadline:
        assert '[headless-blocked]' not in host_log.read_text(), 'HOST stopped before GO'
        for side in {'client1', 'guest1'} - active.keys():
            select(side)
            rows = [json.loads(row.split('[race-clock] ', 1)[1]) for row in dataset()['log']
                    if '[race-clock] {' in row]
            played = [row for row in rows if row['reason'] == 0 and row['window']['validRealSeconds'] > 0]
            if len(played) >= 2 and played[-1]['ticks'] > played[-2]['ticks']:
                active[side] = played[-2:]
                snapshot(side + '-named-room-go')
        time.sleep(.35)
    save('named-room-go', active)
    assert len(active) == 2, 'Both participants in A must reach GO'


def exercise_named_room_end():
    start_named_race()
    host_log = ROOT.parent / 'host-1.log'
    other_log = ROOT.parent / 'host-2.log'
    windowed('guest1')
    assert js("return document.querySelector('#room-end').hidden && Module.netIpxRoomRequest(7, 0)")
    windowed('client1')
    key('escape')
    expect([('paused', 'continue')], 14)
    snapshot('named-room-creator-pause')
    element_click('#room-end')
    element_click('#room-end')
    for side in ('client1', 'guest1'):
        windowed(side)
        expect([('one player', 'connect players', 'options')], 18)
        snapshot(side + '-named-room-ended')
    relay = ROOT.parent / 'relay.log'
    def host_exited(room, file):
        return any(row.get('event') == 'room-host-exit' and row['status'] == 0
                   and row['signal'] is None and row['roomName'] == room
                   and Path(row['file']).name == file
                   for row in (json.loads(line) for line in relay.read_text().splitlines() if line.startswith('{')))
    wait_for(lambda: host_exited('Hometown A', 'host-1.log'), 'Named HOST A failed to exit natively', 18)
    assert 'remaining=0' in host_log.read_text()
    assert not host_exited('Country B', 'host-2.log')
    windowed('client2')
    expect([('multiplayer', 'ready to race', participants['client2'].lower(), participants['guest2'].lower())])
    assert js("""const mode=document.querySelector('#room-mode'); if(mode.disabled)return false;
               mode.value='3'; mode.dispatchEvent(new Event('change')); return true;""")
    wait_for(lambda: 'requested=3 result=131' in other_log.read_text(), 'Room B stopped accepting native settings')
    snapshot('room-b-after-a-exit')
    create_named_lobby('client1', participants['client1'], 'Hometown A', 3, from_main_menu=True)
    leave_native_lobby('client1', 'recreated-empty-a')
    wait_for(lambda: host_exited('Hometown A', 'host-3.log') and
             '[ipx17a-room] closed nativeSession=0 nativeConnections=0' in (ROOT.parent / 'host-3.log').read_text(),
             'Recreated HOST A did not expire', 28)
    assert not host_exited('Country B', 'host-2.log')
    windowed('guest2')
    expect([('multiplayer', 'ready to race', participants['client2'].lower(), participants['guest2'].lower())])
    snapshot('room-b-after-a-expiry')
    save('named-room-end', {'aReturnedToMenu': True, 'aRecreated': True, 'aExpired': True,
                            'bStillInLobby': True, 'bAcceptedModeAfterAExit': True})


def exercise_named_room_quit():
    create_named_lobby('client1', participants['client1'], 'Hometown A', 1)
    join_named_lobby('guest1', participants['guest1'], 'Hometown A')
    start_named_race()
    native_race_quit('guest1', 'named-individual-quit')
    windowed('client1')
    fence = js('return performance.timeOrigin + performance.now()')
    if 'paused' in screen():
        for _ in range(6):
            choice = pause_control()
            if choice == 'continue':
                key('enter')
                break
            key('down' if choice == 'list' else 'left')
        else:
            raise RuntimeError('Survivor could not select Continue')

    def progress():
        rows = [json.loads(line.split('[race-clock] ', 1)[1]) for line in dataset()['log']
                if '[race-clock] {' in line]
        active = [row for row in rows if row['reason'] == 0 and row['sampleMonotonicMs'] >= fence]
        return active[-2:] if len(active) >= 2 and active[-1]['ticks'] > active[-2]['ticks'] else None

    save('named-survivor-after-quit', wait_for(progress, 'Survivor did not continue after Quit', 23))
    native_race_quit('client1', 'named-survivor-exit')


participants = ({'client1': 'Player2'} if named_create_only or (lobby_grace and not (fresh_reconnect or creator_control))
                else {'client1': 'Player2', 'client2': 'Player3'})
if two_named_rooms:
    participants.update(guest1='Player4', guest2='Player5')
elif named_room_quit:
    participants = {'client1': 'Player2', 'guest1': 'Player4'}
new_session()
windows['client1'] = windows.pop('host')
try:
    if named_room_quit:
        assert manifest['netIpx1']['namedRooms']
        exercise_named_room_quit()
        sys.exit(0)
    if named_create_only or two_named_rooms:
        assert manifest['netIpx1']['namedRooms']
        if two_named_rooms:
            exercise_named_rooms()
        else:
            create_named_lobby('client1', participants['client1'], 'Hometown A', 1, cancel=True)
        sys.exit(0)
    if on_demand:
        side, name = 'client1', participants['client1']
        open_discovery(side, name)
        expect([('games available', 'create game'), ('join game', 'refresh game list')], 12)
        assert 'player1' not in screen()
        assert not (ROOT.parent / 'host-1.log').exists()
        windowed(side)
        assert js("const b=document.querySelector('#room-create'); return !b.hidden && !b.disabled;")
        element_click('#room-create')
        fit_window()
        choose_native_join(side, name)
    if on_demand and not mixed:
        join_lobby('client2', participants['client2'])
        verify_creator_options(ROOT.parent / 'host-1.log')
        for client in participants:
            windowed(client)
            snapshot(client + '-on-demand')
        save('on-demand-joined', {'identities': identities, 'start': False})
        if '--on-demand-grace' in sys.argv:
            host_log = ROOT.parent / 'host-1.log'
            relay_log = ROOT.parent / 'relay.log'

            def witness(path, token, count=1, seconds=8):
                deadline = time.monotonic() + seconds
                while time.monotonic() < deadline:
                    if path.is_file() and path.read_text().count(token) >= count:
                        return
                    time.sleep(.2)
                raise RuntimeError(f'missing witness {token} ({count})')

            shown = leave_native_lobby('client1', 'creator-first-leave')
            windowed('client2')
            guest_node = identities['client2']['node']
            assert js('return Module.netIpxRoomRequest(4)')
            witness(host_log, f'node={guest_node} op=4', count=2)
            latest = next(line for line in reversed(host_log.read_text().splitlines())
                          if f'node={guest_node} op=4' in line)
            assert latest.endswith('result=1'), latest
            expect([('multiplayer', 'ready to race')], 8)
            # Reach discovery before the last connected player leaves. A
            # separate expiry control leaves the room vacant for the full lease.
            windowed('client1')
            if 'one player' in shown:
                lobby_discovery('creator-rejoin', name)
            elif 'network (ipx)' in shown:
                key('down')
                key('enter')
            expect([('games available', 'refresh game list')], 12)
            leave_native_lobby('client2', 'guest-last-leave')
            witness(host_log, '[ipx17a-room] vacant')
            windowed('client1')
            point = js("""const r=document.querySelector('#canvas').getBoundingClientRect();
                         return [Math.round(r.x + r.width*.105), Math.round(r.y + r.height*.621)];""")
            click(*point)
            choose_native_join('creator-rejoin', name)
            witness(host_log, '[ipx17a-room] occupied', count=2)
            leave_native_lobby('client1', 'rejoined-creator-leave')
            witness(host_log, '[ipx17a-room] vacant', count=2)
            witness(host_log, '[ipx17a-room] closed nativeSession=0 nativeConnections=0', seconds=26)
            witness(relay_log, '"event":"room-host-exit","status":0')
            windowed('client2')
            assert js("const b=document.querySelector('#room-create'); return !b.hidden && !b.disabled;")
            element_click('#room-create')
            witness(relay_log, '"event":"room-create-request"', count=2)
            witness(ROOT.parent / 'host-2.log', '[ipx17a-await-first-join]')
            save('on-demand-grace', {'guestStillDeniedAfterCreatorLeaves': True,
                                    'creatorRejoinedBeforeExpiry': True, 'newHostCreated': True})
        sys.exit(0)
    if lobby_grace:
        exercise_lobby_grace()
        sys.exit(0)
    for index, (side, name) in enumerate(participants.items()):
        if not (on_demand and index == 0):
            join_lobby(side, name)
        if mixed and index == 0:
            print('[mixed-safari] first joined', flush=True)
            if sys.stdin.readline().strip() != 'join-last':
                raise RuntimeError('last Safari Join cancelled')
    assert len({identity['node'] for identity in identities.values()}) == len(participants)
    assert len({identity['context'] for identity in identities.values()}) == len(participants)
    for side in participants:
        windowed(side)
        roster = expect([('multiplayer', 'ready to race') if mixed else
                         ('multiplayer', 'ready to race', 'player2', 'player3')], 12)
        (ROOT / (side + '-lobby-ocr.txt')).write_text(roster)
        snapshot(side + '-two-players')
    if creator_track_one:
        select_creator_option('track', 3, 1)
    if creator_hot_pursuit:
        select_creator_option('mode', 2, 3)
    for side in participants:
        windowed(side)
        expect([('multiplayer', 'ready to race')], 6)
        choose_lobby_action()
        snapshot(side + '-ready-requested')
    for side in participants:
        windowed(side)
        snapshot(side + '-ready-observed')
    save('completed', {'identities': identities, 'actions': ['Join', 'Ready'], 'start': False})
    if mixed:
        print('[mixed-safari] both Ready requested', flush=True)
    if creator_control:
        start_from_creator()
    if mixed:
        if sys.stdin.readline().strip() != 'verify-config':
            raise RuntimeError('Safari race configuration check cancelled')
    elif '--start-boundary' in sys.argv and not (active_test or creator_control):
        sys.stdin.readline()
    if '--race-config' in sys.argv:
        positive_traffic = os.environ.get('NET_IPX_17D_TRAFFIC') == 'original'
        traces = {}
        need_loading = '--load-world' in sys.argv
        end = time.monotonic() + 12
        while len(traces) < len(participants) and time.monotonic() < end:
            for side in participants.keys() - traces.keys():
                select(side)
                rows = [line for line in dataset()['log'] if any(marker in line for marker in
                        ('[ipx17a-race-', '[ipx17a-loading-local]', '[traffic-storage-native]', '[traffic-constructor]'))]
                if (any('[ipx17a-race-config]' in row for row in rows) and
                    sum('[ipx17a-race-row]' in row for row in rows) >= (players if mixed else len(participants)) and
                    (not need_loading or any('[ipx17a-loading-local]' in row for row in rows)) and
                    (not positive_traffic or any('[traffic-storage-native]' in row for row in rows))):
                    traces[side] = rows
            time.sleep(.2)
        save('race-config', traces)
        if traces.keys() != participants.keys():
            raise RuntimeError('missing native race configuration from one or more Safari clients')
        if creator_hot_pursuit:
            for machine, side in enumerate(participants, 1):
                expected = f'[ipx17a-race-config] pc=474c2c machine={machine} machines=3 humans=2 '
                assert any(expected in line for line in traces[side]), (side, traces[side])
        if mixed:
            print('[mixed-safari] both configurations captured', flush=True)
            if not active_test and sys.stdin.readline().strip() != 'close-windows':
                raise RuntimeError('mixed Safari run stopped after capture')
    if active_test:
        active_safari_race()
finally:
    original_failure = sys.exc_info()[0]
    for side in participants:
        if side in windows:
            try:
                select(side)
                (ROOT / (side + '-browser.log')).write_text('\n'.join(dataset()['log']) + '\n')
                snapshot(side + '-final')
            except Exception as error:
                print(f'{side} evidence unavailable: {error}', file=sys.stderr)
    try:
        call('', method='DELETE')
    except HTTPError as error:
        if original_failure is None or error.code != 404:
            raise
