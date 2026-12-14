#!/usr/bin/env python3
"""Launch ONLY the isolated context probe in Safari; no game/menu input."""
import argparse
import base64
import json
import re
from pathlib import Path
import time
from urllib.request import Request,urlopen
from urllib.error import HTTPError

def main():
    parser=argparse.ArgumentParser(description=__doc__)
    parser.add_argument('--id',required=True)
    parser.add_argument('--scenarios',nargs='+',choices=['draw-sampling','draw-sampling-contract','draw-timing','draw-timing-contract','active-texture-contract','active-texture','dispatch-sampling','triangle-cost','contracts','driver','pattern','fixture','benchmark','query-contracts','query-fault','tmu-reuse','menu-sequence','dispatch-scope','serialized-state','batch-submission','state-delta','sampler-state','video-modes','cost-audit','range-validation'],default=['contracts','driver','pattern','fixture'])
    parser.add_argument('--checks',choices=['primitive','frame'],default='primitive')
    parser.add_argument('--rgba-output',type=Path,help='Probe-only: copy the last existing full RGBA readback; timing from this run is invalid')
    args=parser.parse_args()
    if args.rgba_output:
        target=args.rgba_output.resolve();repository=Path(__file__).resolve().parents[1]
        if len(args.scenarios)!=1 or not any(target.is_relative_to(repository/name) for name in ('local','build')):
            parser.error('RGBA evidence requires one scenario and an ignored local/build output')
    if not args.id.replace('-','').isalnum():parser.error('Unsafe build ID')
    root=Path(__file__).resolve().parents[1]
    output=root/'local/glide3-feasibility/context';output.mkdir(parents=True,exist_ok=True)
    def request(endpoint,data=None,method=None):
        req=Request('http://127.0.0.1:4444'+endpoint,data=json.dumps(data).encode() if data is not None else None,
                    headers={'Content-Type':'application/json'},method=method or ('POST' if data is not None else 'GET'))
        try:
            with urlopen(req,timeout=40) as response:return json.load(response)['value']
        except HTTPError as error:raise RuntimeError(error.read().decode()) from error
    session=request('/session',{'capabilities':{'alwaysMatch':{'browserName':'safari'}}})['sessionId']
    base='/session/'+session
    def state():return request(base+'/execute/sync',{'script':"return {status:document.querySelector('#status')?.textContent,log:window.probeLog||[],ready:document.querySelector('#start')?.disabled===false,ua:navigator.userAgent};",'args':[]})
    try:
        for mode in args.scenarios:
            url='http://127.0.0.1:8001/glide3-context-preview/'+args.id+'/index.html?mode='+mode+'&checks='+args.checks
            request(base+'/url',{'url':url})
            handle=request(base+'/window');request(base+'/window',{'handle':handle})
            request(base+'/window/maximize',{})
            for _ in range(40):
                snapshot=state()
                if snapshot['ready'] or 'failed' in (snapshot['status'] or '').lower():break
                time.sleep(.5)
            if not snapshot['ready']:raise RuntimeError('Probe not ready: '+json.dumps(snapshot))
            if args.rgba_output:
                # Capture already requested readPixels results, never issue extra
                # GL calls. One bounded full-frame copy, standalone probes only.
                request(base+'/execute/sync',{'script':"""
                  const original=WebGL2RenderingContext.prototype.readPixels;
                  WebGL2RenderingContext.prototype.readPixels=function(...a){
                    const result=original.apply(this,a),[x,y,w,h,format,type,destination,offset=0]=a;
                    if(w===640 && h===480 && format===6408 && type===5121 && destination instanceof Uint8Array && destination.length>=offset+w*h*4){
                      window.probeRGBA=destination.slice(offset,offset+w*h*4);window.probeRGBAReads=(window.probeRGBAReads||0)+1;
                    }
                    return result;
                  };
                """,'args':[]})
            element=request(base+'/element',{'using':'css selector','value':'#start'})['element-6066-11e4-a52e-4f735466cecf']
            request(base+'/element/'+element+'/click',{}) # only one launcher click
            # Safari may report click success without delivering it. This is a
            # standalone diagnostic, NOT a native-input/game acceptance test.
            if state()['ready']:
                request(base+'/execute/sync',{'script':"document.querySelector('#start').click();",'args':[]})
            for _ in range(120 if mode in ('draw-sampling','draw-timing') else 30):
                snapshot=state();text='\n'.join(snapshot['log'])
                if any(marker in text for marker in ['DRIVER-DRAW-SAMPLING-PASS','DRIVER-DRAW-SAMPLING-CONTRACT-PASS','DRIVER-DRAW-TIMING-PASS','DRIVER-DRAW-TIMING-CONTRACT-PASS','DRIVER-ACTIVE-TEXTURE-CONTRACT-PASS','DRIVER-ACTIVE-TEXTURE-PASS','DRIVER-DISPATCH-SAMPLING-PASS','DRIVER-TRIANGLE-COST-PASS','DRIVER-RANGE-VALIDATION-PASS','DRIVER-SAMPLER-STATE-PASS','DRIVER-VIDEO-MODES-PASS','DRIVER-WEBGL-CONTRACTS-PASS','DRIVER-TEXTURED-PATTERN-PASS','DRIVER-NORMAL-MODE-PASS','DRIVER-NORMAL-PATTERN-PASS','DRIVER-QUERY-CACHE-PASS','DRIVER-TMU-REUSE-PASS','DRIVER-MENU-SEQUENCE-PASS','DRIVER-SERIALIZED-STATE-PASS','DRIVER-DISPATCH-SCOPE-PASS','DRIVER-BATCH-SUBMISSION-PASS','DRIVER-STATE-DELTA-PASS','[probe-abort]','[probe-caught]']):break
                time.sleep(.5)
            stem=args.id+'-'+mode+('-frame' if args.checks=='frame' else '')
            (output/(stem+'.json')).write_text(json.dumps(snapshot,indent=2)+'\n')
            (output/(stem+'.log')).write_text(text+'\n')
            if '[probe-build]' not in text:raise RuntimeError('Start handler did not run; context unvalidated')
            with urlopen(url.split('index.html')[0]+'modern_glide3_loader.js.symbols',timeout=20) as response:
                symbols=dict(line.split(':',1) for line in response.read().decode().splitlines())
            symbolized=re.sub(r'\b(\d+)@wasm-function\[\1\]',lambda m:symbols.get(m[1],m[0])+' [WASM '+m[1]+']',text)
            (output/(stem+'.symbolized.log')).write_text(symbolized+'\n')
            assert '[webgl-measured]' in text and 'contextVerified=1' in text
            if mode=='draw-sampling':
                assert 'DRIVER-DRAW-SAMPLING-PASS' in text and '[probe-abort]' not in text and '[probe-caught]' not in text
                lines=[line for line in snapshot['log'] if '[draw-sampling-AB]' in line];assert len(lines)==32
                records=[(dict(re.findall(r'(\w+)=([^ ]+)',line.split('metrics=')[0])),json.JSONDecoder().raw_decode(line.split('metrics=',1)[1])[0]) for line in lines]
                for f,m in records:
                    assert f['productionScope']=='1' and f['entireRGBAEqual']=='1' and int(f['rgbaBytes'])==1280*720*4
                    assert m['timingSchema']==4 and m['dispatchSamplingConfigured'] and m['textureUnitReuse']
                    d=m['cpuWallMs']['draw'];expected=96*(4096+int(f['load']))
                    assert d['n']==expected and 'total' not in d and 'max' not in d
                    assert m['drawSamplingConfigured']==(f['sampled']=='1')
                    if f['sampled']=='1':assert d['fullyTimedCalls']==0 and 0<d['sampledCalls']<expected/100
                    else:assert d['sampledCalls']==0 and d['fullyTimedCalls']==expected
                    assert m['cpuWallMs']['dispatch']['fullyTimedCalls']==0
                for load in ['500','3000']:
                    group=[(f,m) for f,m in records if f['load']==load];assert len({f['hash'] for f,m in group})==1
                    for repeat in range(8):
                        pair=[m for f,m in group if int(f['round'])==repeat];assert len(pair)==2
                        assert pair[0]['counters']==pair[1]['counters']
                        for timer in pair[0]['cpuWallMs']:assert pair[0]['cpuWallMs'][timer]['n']==pair[1]['cpuWallMs'][timer]['n'],timer
            elif mode=='draw-sampling-contract':
                assert 'DRIVER-DRAW-SAMPLING-CONTRACT-PASS' in text and '[probe-abort]' not in text and '[probe-caught]' not in text
                lines=[line for line in snapshot['log'] if '[draw-sampling-contract-AB]' in line];assert len(lines)==4
                rows=[json.loads(line.split('metrics=',1)[1]) for line in lines]
                assert all(r['timingSchema']==4 for r in rows)
                assert all(r['counters']==rows[0]['counters'] for r in rows)
                assert all(r['cpuWallMs']['draw']['n']==rows[0]['cpuWallMs']['draw']['n'] for r in rows)
                assert all(r['cpuWallMs']['dispatch']['n']==rows[0]['cpuWallMs']['dispatch']['n'] for r in rows)
            elif mode=='draw-timing':
                assert 'DRIVER-DRAW-TIMING-PASS' in text and '[probe-abort]' not in text and '[probe-caught]' not in text
                lines=[line for line in snapshot['log'] if '[draw-timing-AB]' in line]
                assert len(lines)==48
                records=[(dict(re.findall(r'(\w+)=([^ ]+)',line.split('metrics=')[0])),json.JSONDecoder().raw_decode(line.split('metrics=',1)[1])[0]) for line in lines]
                def verify_policy(f,m,expected):
                    assert m['timingSchema']==3 and m['dispatchSamplingConfigured'] and m['textureUnitReuse']
                    d=m['cpuWallMs']['draw'];assert d['n']==expected and 'total' not in d and 'max' not in d
                    policy=int(f['policy'])
                    assert d['fullyTimedCalls']==(expected if policy in [0,3] else 0)
                    assert d['sampledPopulation']==(expected if policy==1 else 0)
                    assert d['countOnlyControlCalls']==(expected if policy==2 else 0)
                    if policy==1:assert 0<d['sampledCalls']<expected/100
                    else:assert d['sampledCalls']==0
                    assert m['cpuWallMs']['dispatch']['fullyTimedCalls']==0
                for f,m in records:
                    assert f['entireRGBAEqual']=='1' and int(f['rgbaBytes'])==1280*720*4 and f['perFramePhaseClocks']=='0'
                    verify_policy(f,m,96*(4096+int(f['load'])))
                for load in ['500','3000']:
                    group=[(f,m) for f,m in records if f['load']==load]
                    assert len({f['hash'] for f,m in group})==1
                    for repeat in range(8):
                        cases=[m for f,m in group if int(f['round'])==repeat];assert len(cases)==3
                        assert all(cases[0]['counters']==m['counters'] for m in cases)
                        for timer in cases[0]['cpuWallMs']:
                            assert len({m['cpuWallMs'][timer]['n'] for m in cases})==1,timer
                components=[line for line in snapshot['log'] if '[draw-timing-component]' in line];assert len(components)==24
                for line in components:
                    f=dict(re.findall(r'(\w+)=([^ ]+)',line.split('metrics=')[0]));m=json.loads(line.split('metrics=',1)[1]);verify_policy(f,m,262144)
                    assert not any(m['counters'].values())
            elif mode=='draw-timing-contract':
                assert 'DRIVER-DRAW-TIMING-CONTRACT-PASS' in text and '[probe-abort]' not in text and '[probe-caught]' not in text
                lines=[line for line in snapshot['log'] if '[draw-timing-contract-AB]' in line];assert len(lines)==4
                values=[json.loads(line.split('metrics=',1)[1]) for line in lines]
                assert all(m['timingSchema']==3 for m in values)
                assert all(values[0]['counters']==m['counters'] for m in values)
                assert all(m['cpuWallMs']['draw']['n']==values[0]['cpuWallMs']['draw']['n'] for m in values)
                assert all(m['cpuWallMs']['dispatch']['n']==values[0]['cpuWallMs']['dispatch']['n'] for m in values)
            elif mode=='active-texture':
                assert 'DRIVER-ACTIVE-TEXTURE-PASS' in text
                assert '[probe-abort]' not in text and '[probe-caught]' not in text
                lines=[line for line in snapshot['log'] if '[active-texture-AB]' in line]
                assert len(lines)==32
                records=[(dict(re.findall(r'(\w+)=([^ ]+)',line.split('metrics=')[0])),json.JSONDecoder().raw_decode(line.split('metrics=',1)[1])[0]) for line in lines]
                for f,m in records:
                    assert f['entireRGBAEqual']=='1' and int(f['rgbaBytes'])==1280*720*4
                    assert m['textureUnitReuse']==(f['reuse']=='1')
                    assert m['timingSchema'] in [2,4] and m['dispatchSamplingConfigured']
                    assert m['cpuWallMs']['dispatch']['fullyTimedCalls']==0
                    assert m['counters']['triangles']==96*(4096+int(f['load']))
                for load in ['500','3000']:
                    group=[(f,m) for f,m in records if f['load']==load]
                    assert len({f['hash'] for f,m in group})==1
                    for repeat in range(8):
                        pair={f['reuse']:m for f,m in group if int(f['round'])==repeat}
                        a,b=pair['0'],pair['1'];ca,cb=a['counters'],b['counters']
                        assert ca.keys()==cb.keys()
                        for key in ca:
                            if key not in ['glRequests','glBind']:assert ca[key]==cb[key],(load,repeat,key)
                        assert ca['glRequests']-cb['glRequests']==ca['glBind']-cb['glBind']==512*96
                        for key in a['cpuWallMs']:assert a['cpuWallMs'][key]['n']==b['cpuWallMs'][key]['n'],key
            elif mode=='active-texture-contract':
                assert 'DRIVER-ACTIVE-TEXTURE-CONTRACT-PASS' in text and '[probe-abort]' not in text and '[probe-caught]' not in text
                assert text.count('[active-texture-retirement]')==2
                contract=[json.loads(line.split('metrics=',1)[1]) for line in snapshot['log'] if '[active-texture-contract-AB]' in line]
                assert len(contract)==4
                for a,b in [(contract[0],contract[1]),(contract[2],contract[3])]:
                    for key in a['counters']:
                        if key not in ['glRequests','glBind']:assert a['counters'][key]==b['counters'][key],key
                    assert a['counters']['glRequests']-b['counters']['glRequests']==a['counters']['glBind']-b['counters']['glBind']>0
            elif mode=='dispatch-sampling':
                assert 'DRIVER-DISPATCH-SAMPLING-PASS' in text and '[probe-abort]' not in text and '[probe-caught]' not in text
                lines=[line for line in snapshot['log'] if '[dispatch-sampling-AB]' in line]
                assert len(lines)==16 and text.count('entireRGBAEqual=1')==16
                records=[(dict(re.findall(r'(\w+)=([^ ]+)',line.split('metrics=')[0])),json.JSONDecoder().raw_decode(line.split('metrics=',1)[1])[0]) for line in lines]
                for fields,metrics in records:
                    assert metrics['timingSchema'] in [2,4]
                    d=metrics['cpuWallMs']['dispatch']
                    assert 'total' not in d and 'max' not in d and d['n']>0
                    assert d['sampleWeight']==1024
                    if fields['sampled']=='1':assert d['fullyTimedCalls']==0 and 0<d['sampledCalls']<d['n']/100
                    else:assert d['sampledCalls']==0 and d['fullyTimedCalls']==d['n']
                for load in ['500','3000']:
                    group=[(f,m) for f,m in records if f['load']==load]
                    assert len({f['hash'] for f,m in group})==1
                    assert all(int(f['rgbaBytes'])==1280*720*4 and m['counters']['triangles']==96*(4096+int(load)) for f,m in group)
                    for key in ['triangles','glDraw','glRequests','vertexBytes','batchFlushes','uploads','swaps','presents','errorQueries','uniformQueries']:
                        assert len({m['counters'][key] for f,m in group})==1,key
                    assert len({m['cpuWallMs']['dispatch']['n'] for f,m in group})==1
            elif mode=='triangle-cost':
                assert 'DRIVER-TRIANGLE-COST-PASS' in text
                assert '[probe-abort]' not in text and '[probe-caught]' not in text
                rows=[json.loads(re.search(r'metrics=(\{.*\}) runtime=(\{.*\})$',line)[1]) for line in snapshot['log'] if '[triangle-cost-round]' in line]
                assert len(rows)==32 and text.count('[triangle-cost-sampled]')==2 and text.count('[triangle-cost-component]')==28
                assert text.count('entireRGBAEqual=1')==60
                assert text.count('[triangle-cost-observer]')==8
                assert text.count('[triangle-cost-dispatch-timer]')==8
                assert text.count('[triangle-cost-map-scaling]')==12 and text.count('[triangle-cost-map-ranges]')==3
                same_work=['triangles','glDraw','glRequests','vertexBytes','batchFlushes','uploads','swaps','presents','errorQueries','uniformQueries']
                for marker,frames in [('triangle-cost-round',48),('triangle-cost-observer',48),('triangle-cost-dispatch-timer',48),('triangle-cost-map-scaling',24)]:
                    for load in [500,3000]:
                        records=[json.JSONDecoder().raw_decode(line.split('metrics=',1)[1])[0]['counters'] for line in snapshot['log'] if '['+marker+']' in line and 'load='+str(load)+' ' in line]
                        assert records and all(row['triangles']==frames*(4096+load) for row in records)
                        for key in same_work:assert len({row[key] for row in records})==1,(marker,load,key)
                for offset in range(0,32,8):
                    by_load={n:[rows[offset+i] for i,line in enumerate([l for l in snapshot['log'] if '[triangle-cost-round]' in l][offset:offset+8]) if ('load='+str(n)+' ') in line] for n in [500,3000]}
                    for group in by_load.values():
                        assert len(group)==4
                        for key in ['triangles','glDraw','glRequests','vertexBytes','batchFlushes','uploads','swaps','presents','errorQueries','uniformQueries']:
                            assert len({row['counters'][key] for row in group})==1,key
            elif mode=='range-validation':
                assert 'DRIVER-RANGE-VALIDATION-PASS' in text and text.count('[range-validation-GPU-AB]')==4
                assert '[probe-abort]' not in text and '[probe-caught]' not in text
                rows=[re.search(r'metrics=(\{.*\}) runtime=(\{.*\})$',line) for line in snapshot['log'] if '[range-validation-GPU-AB]' in line]
                rows=[(json.loads(m[1]),json.loads(m[2])) for m in rows]
                for a,b in [(rows[0],rows[1]),(rows[2],rows[3])]:
                    for key in ['triangles','lines','glDraw','glRequests','vertexBytes','batchFlushes','uploads','swaps','presents','errorQueries','contextAcquires']:
                        assert a[0]['counters'][key]==b[0]['counters'][key],key
                    assert a[1]['metrics']['otherWait']['n']-b[1]['metrics']['otherWait']['n']==2*a[0]['counters']['triangles']
            elif mode=='cost-audit':
                assert 'DRIVER-COST-AUDIT-PASS' in text and text.count('[cost-audit-AB]')==4
                assert '[probe-abort]' not in text and '[probe-caught]' not in text
                measurements=[re.search(r'metrics=(\{.*\}) costs=(\{.*\})$',line) for line in snapshot['log'] if '[cost-audit-AB]' in line]
                values=[(json.loads(m[1]),json.loads(m[2])) for m in measurements]
                for a,b in [(values[0],values[1]),(values[2],values[3])]:
                    for key in ['triangles','lines','glDraw','glRequests','vertexBytes','batchFlushes','uploads','swaps','presents','errorQueries','contextAcquires']:
                        assert a[0]['counters'][key]==b[0]['counters'][key],key
                    assert not a[1]['timings'] and any(row[3] for row in b[1]['timings'])
            elif mode=='video-modes':
                assert 'DRIVER-VIDEO-MODES-PASS' in text and text.count('[video-menu-roundtrip]')==7
                assert text.count('[video-mode-gpu]')==7 and '[video-menu-cancel]' in text
                assert all(f'[video-mode-gpu] {mode}' in text for mode in ('1920x1080','2560x1440','3840x2160'))
                assert '[video-lfb-reservation-failure]' in text and '[webgl-open-failed]' in text
                assert '[probe-abort]' not in text and '[probe-caught]' not in text
            elif mode=='sampler-state':
                assert 'DRIVER-SAMPLER-STATE-PASS' in text and text.count('[sampler-state-AB]')==4
                assert text.count('[sampler-epoch-contract]')==2
                samples=[json.loads(line.split('metrics=',1)[1]) for line in snapshot['log'] if '[sampler-state-AB]' in line]
                assert len(samples)==4 and text.count('entireRGBAEqual=1')==4 and '[probe-abort]' not in text
                for a,b in [(samples[0],samples[1]),(samples[2],samples[3])]:
                    ca,cb=a['counters'],b['counters']
                    assert cb['textureSamplerWrites']<ca['textureSamplerWrites']
                    assert ca['glRequests']-cb['glRequests']==ca['textureSamplerWrites']-cb['textureSamplerWrites']
                    for key in ['triangles','lines','glDraw','vertexBytes','batchFlushes','uploads','swaps','presents','errorQueries','contextAcquires']:
                        assert ca[key]==cb[key],(key,ca[key],cb[key])
            elif mode=='state-delta':
                assert 'DRIVER-STATE-DELTA-PASS' in text and text.count('[state-delta-AB]')==4
                assert text.count('entireRGBAEqual=1')==4 and '[probe-abort]' not in text
            elif mode=='batch-submission':
                assert 'DRIVER-BATCH-SUBMISSION-PASS' in text and text.count('[batch-submission-AB]')==4
                assert text.count('entireRGBAEqual=1')==4 and '[probe-abort]' not in text
            elif mode in ['tmu-reuse','menu-sequence','dispatch-scope','serialized-state']:
                assert ({'tmu-reuse':'DRIVER-TMU-REUSE-PASS','menu-sequence':'DRIVER-MENU-SEQUENCE-PASS','dispatch-scope':'DRIVER-DISPATCH-SCOPE-PASS','serialized-state':'DRIVER-SERIALIZED-STATE-PASS'}[mode]) in text
                assert '[glide3-missing]' not in text and '[glide3-upload-rejected]' not in text and 'pass=0' not in text
            elif mode=='query-contracts':
                assert 'DRIVER-QUERY-CACHE-PASS' in text and text.count('[query-cache-gpu]')==2
                assert 'QUERY-MISSING-UNIFORM-PASS' in text
                assert text.count('uniformQueries=9 repeatedTriangles=128 realLine=1')==2
                assert '[glide3-missing]' not in text and 'pass=0' not in text
            elif mode=='query-fault':
                assert '[intentional-GL-error]' in text
                assert '[glide3-draw-error] boundary=grBufferSwap error=0x500' in text
                assert '[glide3-subset-boundary] grBufferSwap: queued GL draw failed' in text
                assert '[translated-stack]' in text and '[probe-abort]' in text
                assert 'ERROR: returned after injected draw error' not in text
            elif mode=='contracts':
                assert 'DRIVER-WEBGL-CONTRACTS-PASS' in text and 'passed=0' not in text
                assert 'all partial objects deleted=1' in text
                assert 'DRIVER-DISCOVERY-LIFETIME-PASS' in text and 'DRIVER-LFB-CONTRACT-PASS' in text
            elif mode=='benchmark':
                assert 'DRIVER-DIAGNOSTIC-BENCHMARK-PASS' in text
                assert text.count('[controlled-diagnostic-benchmark]')==4 and 'GPUverified=1' in text
                assert '[glide3-missing]' not in text and 'pass=0' not in text
            elif mode=='driver':
                assert 'THRASH_init result=1' in text and '[webgl-open] token=0x' in text
                assert 'DRIVER-NORMAL-MODE-PASS' in text and '[glide3-missing]' not in text
            elif mode=='fixture':
                assert 'DRIVER-TEXTURED-PATTERN-PASS' in text and '[glide3-missing]' not in text
                assert 'pass=0' not in text
                assert 'textures=2 objectsDeleted=1 error=0x0' in text
            else:
                assert 'DRIVER-NORMAL-PATTERN-PASS' in text and '[glide3-missing]' not in text and 'pass=0' not in text
                assert text.count('[normal-mode] THRASH_setvideomode returned=1')==3
                assert '[normal-presentation]' in text and 'objectsDeleted=1 error=0x0' in text
                assert 'fixture context/state setup' not in text
                assert 'DRIVER-ARGB1555-PASS: samples=29' in text
                assert text.count('[argb1555-gpu-sample]')==29
                assert 'DRIVER-LFB-DLL-PASS' in text
                assert 'DRIVER-LINE-PASS: samples=19' in text and text.count('[line-gpu-sample]')==19
                assert 'DRIVER-ARGB4444-PASS: samples=42' in text and text.count('[argb4444-gpu-sample]')==42
                assert 'DRIVER-RASTER-CONTRACT-PASS: samples=5' in text and text.count('[native-quad-gpu]')==5
                assert 'DRIVER-OPAQUE-SKY-PASS' in text
                assert 'DRIVER-FOG-PASS' in text and text.count('[fog-gpu-sample]')>=15
                assert 'DRIVER-FOG-LEVELS-PASS: samples=52' in text
            if args.rgba_output:
                capture=request(base+'/execute/sync',{'script':"""
                  if(!window.probeRGBA)throw Error('No existing full RGBA readback captured');
                  let binary='';for(let i=0;i<probeRGBA.length;i+=16384)binary+=String.fromCharCode(...probeRGBA.subarray(i,i+16384));
                  return {base64:btoa(binary),reads:probeRGBAReads};
                """,'args':[]})
                pixels=base64.b64decode(capture['base64'],validate=True);assert len(pixels)==640*480*4
                args.rgba_output.write_bytes(pixels)
                print('EXISTING-READBACK-COPY:',len(pixels),'bytes;',capture['reads'],'reads; timing from this run INVALID')
            print(mode,snapshot['status'])
            for line in snapshot['log']:
                if any(key in line for key in ('[webgl-measured]','[webgl-open]','[synthetic-pattern]','[driver-gpu-sample]','[argb1555-gpu-sample]','DRIVER-ARGB1555-PASS','DRIVER-TEXTURED-PATTERN-PASS','[driver-init-complete]','[glide3-missing]','[driver-open-request]','DRIVER-WEBGL-CONTRACTS-PASS')):print(line)
    finally:request(base,method='DELETE')

if __name__=='__main__':main()
