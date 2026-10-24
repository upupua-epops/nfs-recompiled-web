#!/usr/bin/env python3
"""Control only a locally recorded Safari performance session on game port 8001."""
import argparse
import base64
import json
from pathlib import Path
import time
from urllib.request import Request, urlopen
from urllib.error import HTTPError

PROJECT=Path(__file__).resolve().parents[1]
RECORD=PROJECT/'local/web-performance/safari-inspection-session.json'
KEYS={'escape':'\ue00c','enter':'\ue006','up':'\ue013','down':'\ue015','left':'\ue012','right':'\ue014','space':' '}


def request(path, body=None, method=None):
    req=Request('http://127.0.0.1:4444'+path,
                data=json.dumps(body).encode() if body is not None else None,
                headers={'Content-Type':'application/json'},method=method or ('POST' if body is not None else 'GET'))
    try:
        with urlopen(req,timeout=40) as response:return json.load(response)['value']
    except HTTPError as error:raise RuntimeError(error.read().decode()) from error


def main():
    parser=argparse.ArgumentParser(description=__doc__)
    parser.add_argument('--start',action='store_true')
    parser.add_argument('--key',choices=KEYS)
    parser.add_argument('--hold',type=float,default=.1,help='Native key hold in seconds (maximum 10)')
    parser.add_argument('--audio',action='store_true')
    parser.add_argument('--click-at',nargs=2,type=float,metavar=('GAME_X','GAME_Y'),help='Native click in 640x480 game coordinates')
    parser.add_argument('--phase',choices=['intro','menu','race'])
    parser.add_argument('--wait',type=float,default=0)
    parser.add_argument('--label',default='inspection')
    parser.add_argument('--close',action='store_true')
    args=parser.parse_args()
    if not 0 <= args.wait <= 60:parser.error('--wait must be between 0 and 60 seconds')
    if not 0 < args.hold <= 10:parser.error('--hold must be greater than zero and at most 10 seconds')
    if args.start:
        if RECORD.exists():raise RuntimeError('Close the recorded session before starting another')
        session=request('/session',{'capabilities':{'alwaysMatch':{'browserName':'safari'}}})['sessionId']
        info=json.loads((PROJECT/'build/web-perf/build-info.json').read_text())
        RECORD.write_text(json.dumps({'session':session,'build':info['id']}))
    state=json.loads(RECORD.read_text());base='/session/'+state['session']
    def js(script):return request(base+'/execute/sync',{'script':script,'args':[]})
    def click(selector):
        el=request(base+'/element',{'using':'css selector','value':selector})['element-6066-11e4-a52e-4f735466cecf']
        request(base+'/element/'+el+'/click',{})
    if args.close:
        request(base,method='DELETE');RECORD.unlink();return
    if args.start:
        request(base+'/window/rect',{'x':100,'y':80,'width':1100,'height':900})
        request(base+'/url',{'url':'http://127.0.0.1:8001/nfs3hp.html'})
        handle=request(base+'/window');request(base+'/window',{'handle':handle})
        for _ in range(30):
            if js("return !document.querySelector('#start').disabled && !document.hidden"):break
            time.sleep(1)
        if state['build'] not in js("return document.querySelector('#build').textContent"):raise RuntimeError('Build mismatch')
        click('#start');time.sleep(2)
        if not js("return logLines.some(l=>l.includes('Starting with data/CD root'))"):
            raise RuntimeError('Native Start click not delivered; session retained for diagnosis')
    if args.phase:js('window.nfsPerformance.mark('+json.dumps(args.phase)+');')
    if args.audio:click('#audio')
    if args.click_at:
        rect=js("const r=document.querySelector('#canvas').getBoundingClientRect(); return {x:r.x,y:r.y,w:r.width,h:r.height};")
        scale=min(rect['w']/640,rect['h']/480)
        x=round(rect['x']+(rect['w']-640*scale)/2+args.click_at[0]*scale)
        y=round(rect['y']+(rect['h']-480*scale)/2+args.click_at[1]*scale)
        request(base+'/actions',{'actions':[{'type':'pointer','id':'gameMouse','parameters':{'pointerType':'mouse'},'actions':[
            {'type':'pointerMove','origin':'viewport','x':x,'y':y,'duration':100},
            {'type':'pointerDown','button':0},{'type':'pause','duration':100},{'type':'pointerUp','button':0}]}]})
    if args.key:
        js("if(!window.nfsKeyTrace){window.nfsKeyTrace=[]; document.addEventListener('keydown',e=>{window.nfsKeyTrace.push({key:e.key,code:e.code,trusted:e.isTrusted,target:e.target.id});});}")
        # Focus without a center click that could activate an unrelated menu item.
        js("document.querySelector('#canvas').focus();")
        request(base+'/actions',{'actions':[{'type':'key','id':'gameKeys','actions':[
            {'type':'keyDown','value':KEYS[args.key]},{'type':'pause','duration':round(args.hold*1000)},
            {'type':'keyUp','value':KEYS[args.key]}]}]})
    if args.wait:time.sleep(args.wait)
    report=js("return {browserNowMs:performance.now(),build:document.querySelector('#build').textContent,hidden:document.hidden,status:document.querySelector('#status').textContent,keyEvents:window.nfsKeyTrace||[],performance:window.nfsPerformance.snapshots,log:logLines.join('\\n')}")
    output=PROJECT/'local/web-performance'/(state['build']+'-'+args.label)
    with output.with_suffix('.json').open('x') as f:json.dump(report,f,indent=2)
    with output.with_suffix('.png').open('xb') as f:f.write(base64.b64decode(request(base+'/screenshot')))
    print('Saved',output,'hidden',report['hidden'],'status',report['status'])


if __name__=='__main__':main()
