#!/usr/bin/env python3
"""Start two real Safari WASM instances. No game menu navigation or race input.

Keeps its own WebDriver session for the subsequent manual lobby check. Evidence
is written only to an ignored NEW local/ directory, never browser databases.
"""
import argparse
import base64
import json
from pathlib import Path
import time
from urllib.request import Request,urlopen

def main():
    p=argparse.ArgumentParser(description=__doc__)
    p.add_argument('--id',required=True);p.add_argument('--output',type=Path,required=True)
    a=p.parse_args()
    if not all(c.isalnum() or c=='-' for c in a.id):p.error('Safe build identifier required')
    root=Path(__file__).resolve().parents[1];out=a.output.resolve()
    if not out.is_relative_to(root/'local'):p.error('Ignored local/ evidence directory required')
    out.mkdir(exist_ok=False)
    def req(endpoint,data=None,method=None):
        request=Request('http://127.0.0.1:4444'+endpoint,data=json.dumps(data).encode() if data is not None else None,
                        headers={'Content-Type':'application/json'},method=method or ('POST' if data is not None else 'GET'))
        with urlopen(request,timeout=50) as r:return json.load(r)['value']
    session=req('/session',{'capabilities':{'alwaysMatch':{'browserName':'safari'}}})['sessionId']
    base='/session/'+session
    def script(code):return req(base+'/execute/sync',{'script':code,'args':[]})
    def snapshot():return script("const m=globalThis.Module||{};return {title:document.title,status:document.querySelector('#status')?.textContent,ready:document.querySelector('#start')?.disabled===false,persistent:!!m.nfsUserStorage,canvas:m.canvas?[m.canvas.width,m.canvas.height]:null,log:[...(window.previewBootstrap||[]),...(window.previewMilestones||[]),...(window.previewLog||[])]}")
    result={'session':session,'scope':'Startup only; native lobby/handshake still pending','instances':[]}
    (out/'session.json').write_text(json.dumps(result,indent=2)+'\n')
    for role in ['host','client']:
        if role=='client':
            created=req(base+'/window/new',{'type':'window'})
            req(base+'/window',{'handle':created['handle']})
        handle=req(base+'/window');url=f'http://127.0.0.1:8001/glide3-game-preview/{a.id}/nfs3hp.html?netRole={role}'
        req(base+'/url',{'url':url});deadline=time.monotonic()+90
        while time.monotonic()<deadline:
            state=snapshot()
            if state['title']=='Error response':raise RuntimeError('Preview URL returned an HTTP error; verify the actual server root')
            if state['ready']:break
            if 'failed' in (state['status'] or '').lower():raise RuntimeError(state)
            time.sleep(1)
        assert state['ready'] and not state['persistent'],state
        element=req(base+'/element',{'using':'css selector','value':'#start'})['element-6066-11e4-a52e-4f735466cecf']
        req(base+'/element/'+element+'/click',{})
        # No automatic introduction skip: this launcher diagnostic supplies only
        # the user's permitted Start click, then observes native progress.
        for _ in range(4):time.sleep(5);state=snapshot()
        (out/(role+'.json')).write_text(json.dumps(state,indent=2)+'\n')
        (out/(role+'.log')).write_text('\n'.join(dict.fromkeys(state['log']))+'\n')
        (out/(role+'.png')).write_bytes(base64.b64decode(req(base+'/screenshot')))
        result['instances'].append({'role':role,'window':handle,'url':url,'status':state['status']})
        assert len({v['window'] for v in result['instances']})==len(result['instances']),'Independent documents required'
        (out/'session.json').write_text(json.dumps(result,indent=2)+'\n')
        print(role,state['status'],flush=True)
    print(json.dumps(result,indent=2))

if __name__=='__main__':main()
