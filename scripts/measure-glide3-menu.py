#!/usr/bin/env python3
"""Measure an idle menu: Start, one permitted intro Escape, then NO game input."""
import argparse
import base64
import json
import re
import subprocess
import time
from datetime import datetime
from pathlib import Path
from urllib.request import Request, urlopen


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('--id', required=True)
    parser.add_argument('--label', required=True)
    parser.add_argument('--windows', type=int, default=6)
    parser.add_argument('--bridge-scope',choices=['serialized','export'],default='serialized')
    parser.add_argument('--bridge-mode',choices=['reuse','per-call'],default='reuse')
    parser.add_argument('--clear-trace',action='store_true',help='Separate one-shot GPU clear proof; NOT a performance comparison')
    parser.add_argument('--checks', choices=['frame', 'primitive'], default='frame')
    parser.add_argument('--capture-screen', action='store_true', help='One final screenshot AFTER measurement, only when needed')
    parser.add_argument('--clock-snapshot',action='store_true',help='After measurement, verify a fresh passive clock publication; no game input')
    args = parser.parse_args()
    if not all(re.fullmatch(r'[A-Za-z0-9-]+', s) for s in [args.id, args.label]) or not 3 <= args.windows <= 12:
        parser.error('Safe IDs and 3..12 windows required')
    output = Path(__file__).resolve().parents[1] / 'local/glide3-feasibility/menu-query-comparison'
    output.mkdir(parents=True, exist_ok=True)

    def request(endpoint, data=None, method=None):
        req = Request('http://127.0.0.1:4444' + endpoint,
                      data=json.dumps(data).encode() if data is not None else None,
                      headers={'Content-Type': 'application/json'},
                      method=method or ('POST' if data is not None else 'GET'))
        with urlopen(req, timeout=40) as response:
            return json.load(response)['value']

    session = request('/session', {'capabilities': {'alwaysMatch': {'browserName': 'safari'}}})['sessionId']
    base = '/session/' + session
    records = {}
    snapshots = []
    result = {'id': args.id, 'label': args.label, 'checksRequested': args.checks,
              'procedure': 'Start; one Escape during proven active MAD intro; two stable warmup windows; no menu input',
              'windows': []}

    def script(code):
        return request(base + '/execute/sync', {'script': code, 'args': []})

    def observe(require_visible=True):
        current = script("return {ready:document.querySelector('#start')?.disabled===false,"
                         "status:document.querySelector('#status')?.textContent,visibility:document.visibilityState,"
                         "focus:document.hasFocus(),ua:navigator.userAgent,storage:!!Module.nfsUserStorage,"
                         "canvas:[Module.canvas.width,Module.canvas.height],"
                         "log:[...(window.previewBootstrap||[]),...(window.previewMilestones||[]),...(window.previewLog||[])]};")
        if require_visible:
            assert current['visibility'] == 'visible', 'Hidden Safari document: comparison invalid'
        assert not current['storage'], 'Unexpected persistent storage'
        for line in current.pop('log'):
            records[line] = None
        snapshots.append(current)
        errors = [s for s in records if any(x in s for x in
                  ['[preview-abort]', '[glide3-missing]', '[browser-error]', 'Assertion failed:', '[diagnostic-snapshot-error]'])]
        if errors:
            raise RuntimeError('\n'.join(errors[-3:]))
        return current

    def entries(tag):
        return [(s[:24], json.loads(s.split(tag + ' ', 1)[1])) for s in records if tag + ' ' in s]

    try:
        url = f'http://127.0.0.1:8001/glide3-game-preview/{args.id}/nfs3hp.html?drawChecks={args.checks}'+('&clearTrace=1' if args.clear_trace else '')+('&bridgeMode=per-call' if args.bridge_mode=='per-call' else '')+('&bridgeScope=export' if args.bridge_scope=='export' else '')
        result['url'] = url
        request(base + '/url', {'url': url})
        request(base + '/window', {'handle': request(base + '/window')})
        request(base + '/window/maximize', {})
        subprocess.run(['/usr/bin/osascript', '-e', 'tell application "Safari" to activate'],
                       check=True, capture_output=True)
        deadline = time.monotonic() + 55
        while True:
            current = observe(require_visible=False)
            if current['ready'] and current['visibility'] == 'visible':
                break
            if time.monotonic() > deadline:
                result['readinessFailure']=current
                raise RuntimeError('Runtime readiness timeout: '+json.dumps(current))
            time.sleep(.25)
        button = request(base + '/element', {'using': 'css selector', 'value': '#start'})['element-6066-11e4-a52e-4f735466cecf']
        request(base + '/element/' + button + '/click', {})
        if observe()['ready']:
            script("const b=document.querySelector('#start');if(!b.disabled)b.click();")

        deadline = time.monotonic() + 25
        while True:
            observe()
            # Native movie unlock means actual intro pixels have been presented.
            intro = any('[startup-mad-progress] operation=unlock' in s and
                        (match := re.search(r'framesPresented=(\d+)', s)) and int(match[1]) >= 30
                        for s in records)
            intro = intro and any('[startup-file-read]' in s and 'titleav.mad' in s for s in records)
            menu = any('[startup-file-open]' in s and '.mnu' in s for s in records)
            if intro and not menu:
                break
            if menu or time.monotonic() > deadline:
                raise RuntimeError('No safe intro-only input point; no Escape sent')
            time.sleep(.1)
        result['introEscapeAt'] = datetime.now().astimezone().isoformat()
        # Focus changes are not game input; the actual skip is the native
        # WebDriver key pair, never a synthetic SDL event or guest assignment.
        script("document.querySelector('#canvas').focus();")
        request(base + '/actions', {'actions': [{'type': 'key', 'id': 'intro-only', 'actions': [
            {'type': 'keyDown', 'value': '\ue00c'}, {'type': 'pause', 'duration': 80},
            {'type': 'keyUp', 'value': '\ue00c'}]}]})
        # This is the ONLY in-game input. In particular there is no retry after
        # the menu could have appeared, no option navigation and no race start.
        deadline = time.monotonic() + 155
        seen = set()
        consecutive = 0
        previous = None
        while time.monotonic() < deadline:
            observe()
            for stamp, summary in sorted(entries('[glide3-summary]')):
                if stamp in seen:
                    continue
                seen.add(stamp)
                moment = datetime.fromisoformat(stamp.replace('Z', '+00:00'))
                elapsed = (moment - previous).total_seconds() if previous else None
                previous = moment
                c = summary['counters']
                stable = c['triangles'] > 100 and c['presents'] > 0 and not any(c[k] for k in ['uploads', 'frontWrites', 'readbacks'])
                consecutive = consecutive + 1 if stable else 0
                if consecutive <= 2:
                    continue
                assert elapsed and elapsed > 0
                result['windows'].append({'timestamp': stamp, 'seconds': elapsed, 'glide3': summary})
                if len(result['windows']) == args.windows:
                    break
            if len(result['windows']) == args.windows:
                break
            time.sleep(1)
        if len(result['windows']) != args.windows:
            raise RuntimeError('Insufficient stable menu windows')
        # Match each reset window's SDK and launcher metrics, logged together.
        for window in result['windows']:
            moment = datetime.fromisoformat(window['timestamp'].replace('Z', '+00:00'))
            for tag, key in [('[preview-performance]', 'runtime'), ('[launcher-log-cost]', 'logCost')]:
                matches = [(abs((datetime.fromisoformat(stamp.replace('Z', '+00:00')) - moment).total_seconds()), data)
                           for stamp, data in entries(tag)]
                distance, data = min(matches, key=lambda pair: pair[0])
                assert distance < .1, (tag, distance)
                window[key] = data
        result['seconds'] = sum(w['seconds'] for w in result['windows'])
        # Old baseline builds do not expose this field and checked every draw.
        result['primitiveChecksObserved'] = all(w['glide3'].get('primitiveChecks', True) for w in result['windows'])
        result['presentations'] = sum(w['glide3']['counters']['presents'] for w in result['windows'])
        result['presentationsPerSecond'] = result['presentations'] / result['seconds']
        result['final'] = snapshots[-1]
        if args.clock_snapshot:
            ticket=script('return Module._nfs_glide3_race_request();')
            deadline=time.monotonic()+3
            while script('return Module._nfs_glide3_race_completed();')<ticket and time.monotonic()<deadline:time.sleep(.025)
            assert script('return Module._nfs_glide3_race_completed();')>=ticket,'Fresh observer publication timed out'
            result['raceClockSnapshot']=json.loads(script('return Module.UTF8ToString(Module._nfs_glide3_race_snapshot());'))
            assert result['raceClockSnapshot']['reason']==1 and result['raceClockSnapshot']['total']['validRealSeconds']==0,'Menu incorrectly counted as active racing'
        if args.capture_screen:
            image = output / (args.label + '.png')
            image.write_bytes(base64.b64decode(request(base + '/screenshot')))
            result['screenshot'] = image.name
        print(json.dumps({k: v for k, v in result.items() if k != 'windows'}, indent=2))
    finally:
        (output / (args.label + '.json')).write_text(json.dumps(result, indent=2) + '\n')
        (output / (args.label + '.log')).write_text('\n'.join(records) + '\n')
        request(base, method='DELETE')


if __name__ == '__main__':
    main()
