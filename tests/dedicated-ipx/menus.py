"""Drive the original NFS III interface through local Safari WebDriver."""
from pathlib import Path
import re
import struct
import tempfile

shared = safari_helpers_dir / 'webdriver.py'
exec(compile(shared.read_text(), str(shared), 'exec'))
ROOT = Path.cwd() / 'local/input-lag-2'
ALL_SIDES = ('host','client','client2','client3')
sides = ALL_SIDES
join_order = ()
ready_order = ()
def client_sides():
    return sides[1:]
temp = Path(tempfile.mkdtemp(prefix='nfs-ipx-j1-ui-'))


# Keep full captures while keeping the controller output short.
def snapshot(label):
    data=dataset()
    data['context']=call('/window')
    data['controllerEpoch']=time.time()
    path=ROOT/label
    with path.with_suffix('.json').open('x') as f:
        json.dump(data,f,indent=2)
    with path.with_suffix('.png').open('xb') as f:
        f.write(base64.b64decode(call('/screenshot')))
    print('Capture',label,'window',data['viewport'],'hidden',data['hidden'],flush=True)

def unlocked():
    status = subprocess.check_output(['/usr/sbin/ioreg', '-n', 'Root', '-d1', '-c', 'IORegistryEntry'], text=True)
    if '"CGSSessionScreenIsLocked"=Yes' in status:
        raise RuntimeError('macOS login session locked')

def reveal_canvas():
    js("const canvas=document.querySelector('#canvas'); if(canvas) canvas.scrollIntoView({block:'center',inline:'center'}); return true;")

def fit_window():
    call('/window/rect', {'x':50,'y':55,'width':1320,'height':1100})
    do(['focus'])
    reveal_canvas()

def pic():
    path = temp / 'menu.png'
    path.write_bytes(base64.b64decode(call('/screenshot')))
    return path

def screen():
    reveal_canvas()
    return subprocess.check_output([OCR, str(pic())], text=True).lower()

def expect(phrases, timeout=9):
    deadline = time.monotonic() + timeout
    while True:
        unlocked()
        found = screen()
        if any(all(part in found for part in alternative) for alternative in phrases):
            return found
        if time.monotonic() >= deadline:
            raise RuntimeError('Expected ' + str(phrases) + ', observed ' + found[-800:])
        time.sleep(0.4)

def open_game(role, url):
    unlocked()
    do(['open', role, url])
    do(['start-dom'])
    time.sleep(5)
    fit_window()
    key('enter')
    expect([('one player', 'connect players')], 35)

def choose_connect():
    positions={'one':(.106,.407),'two':(.106,.481),'connect':(.106,.554),'load':(.106,.626)}
    for _ in range(14):
        state=gold_selection(positions)
        print('Game Setup control', state,flush=True)
        if state=='connect':
            key('enter')
            return
        key('up' if state=='load' else 'down')
        time.sleep(.2)
    raise RuntimeError('Connect Players native selection did not converge')

def network(name, rejoin=False):
    do(['focus'])
    if rejoin:
        choose_connect()
    else:
        for value in ('down','down','enter'): key(value)
    setup=expect([('please enter your name',),('network (ipx)',)])
    if 'please enter your name' in setup and 'network (ipx)' not in setup:
        if name != 'Player1' and not rejoin:
            for value in ('backspace', name[-1]): key(value)
        key('enter')
        time.sleep(.5)
        if 'please enter your name' in screen(): key('enter')
    text = expect([('connect players','network (ipx)','serial')])
    assert 'network (tcp)' not in text and 'network (tcp/ip)' not in text
    do(['focus'])
    key('down')
    snapshot(active_trial+'-provider-'+name.lower())
    key('enter')
    print('Selected first native provider IPX',name,flush=True)
    expect([('games available', 'create game'), ('join game', 'refresh game list')], 12)
    time.sleep(3.6)

def gold_selection(choices=None):
    x, y, w, h, view_w, view_h = js("""const r = document.querySelector('#canvas').getBoundingClientRect();
        return [r.x,r.y,r.width,r.height,innerWidth,innerHeight];""")
    bmp = temp / 'menu.bmp'
    subprocess.check_call(['/usr/bin/sips', '-s', 'format', 'bmp', '-Z', '750',
                           str(pic()), '--out', str(bmp)], stdout=subprocess.DEVNULL)
    data = bmp.read_bytes()
    offset, = struct.unpack_from('<I',data,10)
    width,height,planes,bits = struct.unpack_from('<iiHH',data,18)
    if bits not in (24,32):
        raise ValueError(f'Unexpected BMP format {bits}')
    stride = ((width*bits+31)//32)*4
    half_width=max(5,round(w*width/view_w*.047))
    half_height=max(3,round(h*abs(height)/view_h*.013))
    def region(sx,sy):
        center_x = int((x+w*sx)*width/view_w)
        center_y = int((y+h*sy)*abs(height)/view_h)
        amount = 0
        for row in range(max(0,center_y-half_height), min(abs(height),center_y+half_height)):
            base = offset+(abs(height)-row-1 if height>0 else row)*stride
            for col in range(max(0,center_x-half_width), min(width,center_x+half_width)):
                i=base + col*(bits//8)
                b,g,r=data[i:i+3]
                if r>=161 and g>=115 and b<82 and r>=g: amount+=1
        return amount
    choices = choices or {'create':(.105,.405),'join':(.105,.478),'refresh':(.105,.621),
               'back':(.105,.97),'options':(.738,.93),'exit':(.906,.93)}
    active = {name:region(*position) for name, position in choices.items()}
    keyname=max(active,key=active.get)
    return keyname if active[keyname]>=12 else 'list'

def choose_create():
    for _ in range(24):
        selection=gold_selection()
        print('Create navigation', selection, flush=True)
        if selection=='create':
            key('enter')
            expect([('enter game name',)])
            return
        if selection=='back':
            # Back places the cursor below the game list. Bring it to the
            # height of Create before moving left again.
            for _ in range(4): key('up')
        else:
            key({'exit':'left','options':'left','list':'left',
                 'refresh':'left','join':'up'}[selection])
        time.sleep(.16)
    raise RuntimeError('Create Game selection did not converge')

def create_game(tag, rejoin=False):
    select('host')
    network('Player1', rejoin)
    choose_create()
    key('enter')
    expect([('host game','client-server')])
    key('enter')
    expect([('multiplayer','start race'),('multiplayer','chevrolet','class restriction')])
    snapshot(tag+'-host-lobby')

def join_game(tag, rejoin=False, side='client'):
    select(side)
    network('Player'+str(sides.index(side)+1), rejoin)
    expect([('games available','player')])
    snapshot(tag+'-'+side+'-list')
    for _ in range(12):
        choice = gold_selection()
        print('Join navigation', choice, flush=True)
        if choice == 'join': break
        key({'options':'left','exit':'left','back':'left','list':'left',
             'create':'down','refresh':'up'}[choice])
        time.sleep(.2)
    if gold_selection()!='join':
        raise RuntimeError('Join Game control not selected')
    key('enter')
    expect([('multiplayer','ready to race'),('multiplayer','class restriction')],15)
    snapshot(tag+'-'+side+'-join')
    select('host')
    snapshot(tag+'-host-join-'+side)

def new_session():
    global base
    if base is not None:
        try:
            call('', method='DELETE')
        except Exception as error:
            if getattr(error,'code',None) != 404: raise
        base=None
        windows.clear()
    do(['session'])

def collect_identities(tag, url):
    identities={}
    for side in sides:
        select(side)
        data=dataset()
        found=[node for row in data['log']
               for node in re.findall(r'\[netipx1\] ready /netipx1/ipx2 node=([0-9a-f]{12})',row)]
        assert data['url']==url and len(found)==1, (tag,side,found)
        assert sum('[preview-start]' in row for row in data['log'])==1,(tag,side)
        identities[side]={'context':call('/window'),'node':found[0]}
    assert len({i['context'] for i in identities.values()})==len(sides)
    assert len({i['node'] for i in identities.values()})==len(sides)
    with (ROOT/(tag+'-identities.json')).open('x') as f:
        json.dump(identities,f,indent=2)
    print('IDENTITIES',tag,json.dumps(identities),flush=True)


def trial(tag, url):
    global join_order, ready_order, active_trial
    active_trial=tag
    peers=client_sides()
    repetition=tag.rsplit('-',1)[-1].removeprefix('r')
    order=int(repetition)-1 if repetition.isdigit() else 0
    shift=order%len(peers)
    join_order=peers[shift:]+peers[:shift]
    ready_order=tuple(reversed(join_order))
    print('ORDERS',tag,'Join',join_order,'Ready',ready_order,flush=True)
    with (ROOT/(tag+'-orders.json')).open('x') as f:
        json.dump({'join':join_order,'ready':ready_order},f)
    new_session()
    side='host'
    try:
        open_game(side,url)
        create_game(tag)
        for side in join_order:
            open_game(side,url)
            join_game(tag,side=side)
        collect_identities(tag,url)
    except Exception:
        unlocked()
        select(side)
        snapshot(tag+'-error-'+side)
        raise


def lobby_control():
    return gold_selection({'race':(.549,.929),'back':(.085,.970),
                           'options':(.74,.929),'exit':(.91,.929)})

def choose_lobby_action():
    for _ in range(24):
        state = lobby_control()
        print('Lobby control', state, flush=True)
        if state == 'race':
            key('enter')
            return
        key({'back':'down','options':'up','exit':'up','list':'down'}[state])
        time.sleep(.16)
    raise RuntimeError('No native race button selected')

def windowed(side):
    select(side)
    js("if (document.fullscreenElement) document.exitFullscreen(); return true;")
    time.sleep(.6)
    do(['focus'])
    reveal_canvas()

def race_start(tag):
    for side in (*client_sides(),'host'): windowed(side)
    for side in ready_order:
        windowed(side)
        expect([('ready to race','player')])
        choose_lobby_action()
        time.sleep(.8)
        snapshot(tag+'-'+side+'-ready')
    windowed('host')
    expect([('start race','player')])
    choose_lobby_action()
    time.sleep(4)
    capture_pair(tag+'-start')


def verify_world_entry():
    for side in sides:
        select(side)
        deadline=time.monotonic()+25
        while time.monotonic()<deadline:
            unlocked()
            event=dataset()['log']
            entered=[r[:24] for r in event if 'pc=4c64cd ' in r]
            if entered:
                current=[json.loads(r.split('[race-clock] ',1)[1]) for r in event
                         if r[:24]>entered[-1] and '[race-clock] ' in r]
                if current and current[-1]['ticks']>64: break
            time.sleep(.5)
        else:
            raise RuntimeError('World entry not witnessed for '+side)


def pause_control():
    return gold_selection({'continue':(.13,.936),'restart':(.49,.936),'quit':(.871,.936)})

def capture_pair(tag):
    for side in sides:
        select(side)
        snapshot(tag+'-'+side)


def surface(side):
    select(side)
    dimension=js("const c=document.querySelector('#canvas'); return [c.width,c.height]")
    assert dimension==[1920,1080], (side,dimension)
    rows=dataset()['log']
    assert any('resolution=0x04380780 target=1920x1080 backing=1920x1080 drawingBuffer=1920x1080' in r for r in rows)
    assert not any('[preview-abort]' in r or 'Cannot bind path=' in r or '[coherence-error]' in r for r in rows)
    return dimension

def timed_world(side):
    select(side)
    deadline=time.monotonic()+45
    while time.monotonic()<deadline:
        unlocked()
        rows=dataset()['log']
        clocks=[json.loads(r.split('[race-clock] ',1)[1]) for r in rows if '[race-clock] ' in r]
        active=[x for x in clocks if x['reason']==0 and x['ticks']>64]
        if len(active)>=2 and active[-1]['ticks']>active[0]['ticks']:
            layouts=surface(side)
            draws=[json.loads(x.split('[glide3-summary] ',1)[1]) for x in rows if '[glide3-summary] ' in x]
            assert any(summary['counters']['presents']>0 for summary in draws)
            print(side,'world ticks',active[0]['ticks'],active[-1]['ticks'],'backing',layouts,flush=True)
            return
        time.sleep(.5)
    raise RuntimeError('Expected advancing race and FullHD '+side)


def multiplayer(tag,url):
    trial(tag,url)
    race_start(tag)
    verify_world_entry()
    for side in sides:
        timed_world(side)
        do(['focus'])
        key('up',3.0)
        snapshot(tag+'-driving-'+side)

def action_sequence(keys):
    actions=[]
    for keyName, duration, gap in keys:
        actions.extend([
            {'type':'keyDown','value':KEYS[keyName]},
            {'type':'pause','duration':duration},
            {'type':'keyUp','value':KEYS[keyName]},
            {'type':'pause','duration':gap},
        ])
    call('/actions',{'actions':[{'type':'key','id':'keyboard','actions':actions}]})

def audit_input(tag):
    data=dataset()
    data['context']=call('/window')
    data['controllerEpoch']=time.time()
    data['timeOrigin']=js('return performance.timeOrigin')
    data['wire']=js('return window.inputWire ? window.inputWire() : null')
    data['canvas']=js("const c=document.querySelector('#canvas'); return [c.width,c.height]")
    data['audit']=js("return JSON.parse(Module.UTF8ToString(Module._nfs_pause_snapshot()))")
    assert data['canvas']==[1920,1080], data['canvas']
    with (ROOT/(tag+'.json')).open('x') as f: json.dump(data,f)
    print('Audit',tag,'events',data['audit'].get('sequence'),'drops',data['audit'].get('diagnosticDrops'),flush=True)
