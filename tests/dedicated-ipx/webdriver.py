import base64
import json
from pathlib import Path
import subprocess
import sys
import time
from urllib.request import Request, urlopen

ROOT = Path(__file__).parent
import os
OCR = str(Path(os.environ['NET_IPX_LAB']) / 'ocr')
DRIVER = 'http://127.0.0.1:4445'
KEYS = dict(escape='\ue00c', enter='\ue007', up='\ue013', down='\ue015',
            left='\ue012', right='\ue014', backspace='\ue003')
base = None
windows = {}

def req(path, body=None, method=None):
    request = Request(DRIVER + path, data=None if body is None else json.dumps(body).encode(),
                      method=method, headers={'Content-Type': 'application/json'})
    with urlopen(request, timeout=40) as response:
        return json.load(response)['value']

def call(path, body=None, method=None): return req(base + path, body, method)

def js(script): return call('/execute/sync', {'script': script, 'args': []})

def element_click(selector):
    item = call('/element', {'using': 'css selector', 'value': selector})
    call('/element/' + item['element-6066-11e4-a52e-4f735466cecf'] + '/click', {})

def click(x, y):
    call('/actions', {'actions': [{'type': 'pointer', 'id': 'mouse',
        'parameters': {'pointerType': 'mouse'}, 'actions': [
            {'type': 'pointerMove', 'origin': 'viewport', 'x': x, 'y': y, 'duration': 100},
            {'type': 'pointerDown', 'button': 0}, {'type': 'pause', 'duration': 120},
            {'type': 'pointerUp', 'button': 0}]}]})

def key(value, hold=0.18):
    value = KEYS.get(value, value)
    def fire(kind):
        call('/actions', {'actions': [{'type': 'key', 'id': 'keyboard',
                          'actions': [{'type': kind, 'value': value}]}]})
    fire('keyDown')
    time.sleep(hold)
    fire('keyUp')

def dataset():
    return js("""return {url:location.href,status:document.querySelector('#status')?.textContent,
      ready:document.querySelector('#start')?.disabled===false,hidden:document.hidden,
      hasFocus:document.hasFocus(),active:document.activeElement?.id,
      fullscreen:!!document.fullscreenElement, viewport:[innerWidth,innerHeight],
      log:window.previewLog||[]};""")

def snapshot(label):
    data = dataset()
    stem = ROOT / label
    with stem.with_suffix('.json').open('x') as file:
        json.dump(data, file, indent=2)
    screenshot = stem.with_suffix('.png')
    with screenshot.open('xb') as file:
        file.write(base64.b64decode(call('/screenshot')))
    rows = data.pop('log')
    print(json.dumps(data), flush=True)
    markers = ('[netipx', 'Out of bounds', 'abort', 'Cannot bind', 'RuntimeError', '[preview-start]')
    print('\n'.join(str(row)[:260] for row in rows if any(marker in str(row) for marker in markers))[-1400:], flush=True)
    print(subprocess.check_output([OCR, str(screenshot)], text=True)[:1050], flush=True)

def select(name):
    handle = windows[name]
    if call('/window') != handle:
        call('/window', {'handle': handle})

def do(command):
    global base
    op = command[0]
    if op == 'session':
        if len(command) > 1:
            sid = Path(command[1]).read_text().strip()
        else:
            sid = req('/session', {'capabilities': {'alwaysMatch': {'browserName': 'safari'}}})['sessionId']
        base = '/session/' + sid
        windows['host'] = call('/window')
        if not (ROOT/'session').exists(): (ROOT/'session').write_text(sid)
    elif op == 'open':
        _, name, url = command
        if name not in windows:
            windows[name] = call('/window/new', {'type': 'window'})['handle']
        select(name)
        call('/window/rect', {'x': 0, 'y': 0, 'width': 1150, 'height': 900})
        call('/url', {'url': url})
        deadline = time.monotonic() + 24
        while not dataset()['ready']:
            if time.monotonic() > deadline: raise RuntimeError('Start did not become available')
            time.sleep(0.4)
    elif op == 'select':
        select(command[1])
    elif op == 'start':
        click(*js("""const r=document.querySelector('#start').getBoundingClientRect();
                  return [Math.round(r.x + r.width/2), Math.round(r.y + r.height/2)];"""))
    elif op == 'start-dom':
        js("document.querySelector('#start').click(); return true;")
    elif op == 'full':
        if not js('return !!document.fullscreenElement'): element_click('#fullscreen')
        time.sleep(0.6)
        js("document.querySelector('#canvas').focus({preventScroll:true}); return document.activeElement.id;")
    elif op == 'focus':
        js("document.querySelector('#canvas').focus({preventScroll:true}); return document.activeElement.id;")
    elif op == 'key':
        for value in command[1:]: key(value)
    elif op == 'hold':
        key(command[1], command[2])
    elif op == 'click':
        click(*command[1:])
    elif op == 'wait':
        time.sleep(command[1])
    elif op == 'capture':
        snapshot(command[1])
    elif op == 'quit':
        call('', method='DELETE')
        sys.exit()
