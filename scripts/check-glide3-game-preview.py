#!/usr/bin/env python3
"""Safari startup only: one launcher click; NEVER game/menu keyboard or mouse input."""
import argparse,base64,json,re,time,subprocess
from pathlib import Path
from urllib.request import Request,urlopen
from urllib.error import HTTPError

def main():
    p=argparse.ArgumentParser(description=__doc__);p.add_argument('--id',required=True);p.add_argument('--seconds',type=int,default=35);p.add_argument('--run-label',default='');p.add_argument('--no-snapshots',action='store_true',help='Controlled observer isolation only; do not change game state');p.add_argument('--diagnostics',choices=['aggregate','verbose'],default='aggregate');p.add_argument('--auto-mirror',action='store_true',help='Arm one mirror capture; verify it waits outside racing, never start a race');p.add_argument('--capture-screen',action='store_true',help='One screenshot only when needed to identify the automatic screen');p.add_argument('--storage-test-root',help='Persistent preview ONLY: explicit /nfs3-storage-test-* namespace; never user databases');p.add_argument('--graphics-audit',action='store_true',help='Enable passive aggregated graphics metadata only; no frame capture or game input');a=p.parse_args()
    if not re.fullmatch(r'[a-zA-Z0-9-]+',a.id) or not 1<=a.seconds<=240:p.error('Safe ID and 1..240 seconds required')
    if a.run_label and not re.fullmatch(r'[a-zA-Z0-9-]+',a.run_label):p.error('Safe run label required')
    if a.storage_test_root and not re.fullmatch(r'/nfs3-storage-test-[a-z0-9-]+',a.storage_test_root):p.error('Only isolated storage test namespaces')
    # Fail before opening Safari: automated runs must never initialize a real
    # Glide3 user namespace accidentally, even when the profile starts empty.
    manifest=Path(__file__).resolve().parents[1]/'build/web-modern-texture-clamp/glide3-game-preview'/a.id/'build-info.json'
    storage_mode=json.loads(manifest.read_text())['storage']
    if storage_mode=='isolated-IDBFS-glide3' and not a.storage_test_root:p.error('Persistent automation requires --storage-test-root; real user databases forbidden')
    if storage_mode!='isolated-IDBFS-glide3' and a.storage_test_root:p.error('Storage test override is only for the persistent profile')
    stem=a.id+('-'+a.run_label if a.run_label else '')
    root=Path(__file__).resolve().parents[1];out=root/'local/glide3-feasibility/game';out.mkdir(exist_ok=True)
    def req(endpoint,value=None,method=None):
        r=Request('http://127.0.0.1:4444'+endpoint,data=json.dumps(value).encode() if value is not None else None,headers={'Content-Type':'application/json'},method=method or ('POST' if value is not None else 'GET'))
        try:
            with urlopen(r,timeout=45) as response:return json.load(response)['value']
        except HTTPError as e:raise RuntimeError(e.read().decode()) from e
    session=req('/session',{'capabilities':{'alwaysMatch':{'browserName':'safari'}}})['sessionId'];base='/session/'+session
    url='http://127.0.0.1:8001/glide3-game-preview/'+a.id+'/nfs3hp.html?diagnostics='+a.diagnostics+('&capture=mirror' if a.auto_mirror else '')+('&storageTestRoot='+a.storage_test_root if a.storage_test_root else '')
    if a.graphics_audit:url+='&graphicsAudit=1'
    def snapshot():return req(base+'/execute/sync',{'script':"return {status:document.querySelector('#status')?.textContent,bootstrap:window.previewBootstrap||[],milestones:window.previewMilestones||[],log:window.previewLog||[],ready:document.querySelector('#start')?.disabled===false,ua:navigator.userAgent,visibility:document.visibilityState,focus:document.hasFocus(),storage:!!Module.nfsUserStorage,storageInfo:Module.nfsUserStorage?.info(),storageDatabases:Object.keys(Module.IDBFS?.dbs||{}),mounts:Module.FS?.root?.mount?.type?.constructor?.name,canvas:[Module.canvas.width,Module.canvas.height],capturePending:Module.nfsPixelCapture?.pending(),captureStatus:document.querySelector('#capture-status')?.textContent,captureCount:Module.nfsPixelCapture?.captures.length};",'args':[]})
    try:
        req(base+'/url',{'url':url})
        # Activate this session's window before its single launcher click.
        # An inactive Safari window can consume the first click as focus only.
        req(base+'/window',{'handle':req(base+'/window')});req(base+'/window/maximize',{})
        # A selected WebDriver window can still belong to a background app.
        # Activate Safari only; never inject any game input to gain focus.
        subprocess.run(['/usr/bin/osascript','-e','tell application "Safari" to activate'],check=True,capture_output=True)
        deadline=time.monotonic()+50
        while True:
            result=snapshot()
            if result['ready'] or 'failed' in (result['status'] or '').lower():break
            if time.monotonic()>deadline:raise RuntimeError('Runtime readiness timeout: '+json.dumps(result))
            time.sleep(.5)
        if not result['ready']:raise RuntimeError(json.dumps(result))
        if result.get('visibility')!='visible':raise RuntimeError('Safari document hidden; no valid foreground performance observation')
        if a.storage_test_root:
            assert result['storageInfo']['root']==a.storage_test_root and result['storageDatabases']==[a.storage_test_root], 'Persistent profile opened an unexpected database'
        else:assert not result['storage'],'Automated startup must not open real user storage'
        # Launcher itself retains a bounded bootstrap and rolling summaries.
        if a.no_snapshots:req(base+'/execute/sync',{'script':"collectDiagnostics=()=>{};record('[observer-isolation] periodic C++ snapshots disabled; all game/GL operations retained');",'args':[]})
        el=req(base+'/element',{'using':'css selector','value':'#start'})['element-6066-11e4-a52e-4f735466cecf']
        req(base+'/element/'+el+'/click',{})
        if snapshot()['ready']:
            # Safari sometimes consumes the native click as window activation.
            # Retry ONLY the still-enabled launcher button, never a game event.
            req(base+'/execute/sync',{'script':"const button=document.querySelector('#start');if(!button.disabled){record('[launcher-test] Native click not delivered; invoking launcher Start only');button.click();}",'args':[]})
        # No game input, no navigation, no options, no race.
        deadline=time.monotonic()+a.seconds
        while time.monotonic()<deadline:
            result=snapshot();text='\n'.join(result['log'])
            if any(s in text for s in ('[preview-abort]','[glide3-missing]','Assertion failed:','[guest-call] Unregistered','[browser-error]')):time.sleep(.5);result=snapshot();break
            time.sleep(5)
        prefix=result.pop('bootstrap',[])
        # The prefix and recent ring can overlap. Keep exact records once,
        # bounded by their combined 12,000 entries; no per-frame aggregation.
        result['log']=list(dict.fromkeys(prefix+result.pop('milestones',[])+result['log']))
        text='\n'.join(result['log'])
        if a.graphics_audit:assert '[graphics-audit-mode] enabled' in text,'Passive graphics audit not enabled'
        if '[preview-start]' not in text:
            (out/(stem+'-launcher-only.json')).write_text(json.dumps(result,indent=2)+'\n')
            raise AssertionError('Launcher click not delivered; no execution claimed')
        if a.storage_test_root:
            assert result['storageInfo']['root']==a.storage_test_root and result['storageDatabases']==[a.storage_test_root]
        else:assert not result['storage'],'Unexpected persistent-storage object'
        if a.auto_mirror:assert result.get('capturePending') and result.get('captureCount')==0,'Capture did not remain armed outside racing'
        (out/(stem+'.json')).write_text(json.dumps(result,indent=2)+'\n');(out/(stem+'.log')).write_text(text+'\n')
        if a.capture_screen:(out/(stem+'.png')).write_bytes(base64.b64decode(req(base+'/screenshot')))
        with urlopen(url.split('?',1)[0].rsplit('/',1)[0]+'/nfs3hp.html.symbols',timeout=15) as r:symbols=dict(line.split(':',1) for line in r.read().decode().splitlines())
        symbolic=re.sub(r'\b(\d+)@wasm-function\[\1\]',lambda m:symbols.get(m[1],m[0])+' [WASM '+m[1]+']',text)
        (out/(stem+'.symbolized.log')).write_text(symbolic+'\n')
        print(result['status']);print('\n'.join(result['log'][-65:]))
    finally:req(base,method='DELETE')
if __name__=='__main__':main()
