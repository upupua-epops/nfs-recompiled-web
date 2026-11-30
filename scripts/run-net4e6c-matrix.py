#!/usr/bin/env python3
"""Original 33-case matrix, unchanged binaries and scenarios, stop on any failure."""
from pathlib import Path
import hashlib,json,os,re,subprocess,sys
ROOT=Path(__file__).resolve().parents[1]
out=Path(sys.argv[1]).resolve();assert out.is_relative_to(ROOT/'local') and not out.exists();out.mkdir(parents=True)
sha=lambda p:hashlib.sha256(p.read_bytes()).hexdigest()
cases=[]
for family,runner,binary,fixture in [
 ('baseline','scripts/run-net4d2b-race.cjs','build/net4d2b-harness-v3/net4d2b_race.js','build/net4d2b-frontend-fixture-v3'),
 ('readiness','scripts/run-net4d3-race.cjs','build/net4d3-harness-v1/net4d3_race.js','build/net4d3-fixture-v1')]:
 for n in [2,3,4,8]:
  for mode in 'ABC':
   name=f'{family}-n{n}-{mode}';folder=out/name
   cases.append(dict(name=name,family=family,n=n,scenario=mode,binary=binary,fixture=fixture,profile=family,
    command=['node',runner,binary,fixture,'local/web-data-glide3-five-fog-v1',str(folder),str(n),mode]))
for k in 'hijklmrs':
 folder=ROOT/f'build/net3a-regression-{k}-v1'
 fixture=next(x.split('=',1)[1] for x in (folder/'CMakeCache.txt').read_text().splitlines() if x.startswith('NET2H_FIXTURE:PATH='))
 name='regression-'+k;binary=str(folder/'net2h_paired.js')
 cases.append(dict(name=name,family='paired',n=2,scenario=k,profile='NET3A legacy '+k,binary=binary,fixture=fixture,
  command=['node','scripts/run-net2h-paired.cjs',binary,fixture,str(out/name),'2']))
cases.append(dict(name='regression-net3a',family='paired',n=2,scenario='net3a-automatic-roles',profile='NET3A candidate',binary='build/net3a-candidate-v1/net2h_paired.js',fixture='build/net3a-early-quit-fixture-v1',
 command=['node','scripts/run-net2h-paired.cjs','build/net3a-candidate-v1/net2h_paired.js','build/net3a-early-quit-fixture-v1',str(out/'regression-net3a'),'2','--automatic-roles']))
assert len(cases)==33
metadata={}
for case in cases:
 binary=(ROOT/case['binary']).resolve()
 if str(binary) not in metadata:
  wasm=binary.with_suffix('.wasm');wat=subprocess.check_output([str(Path(os.environ.get('NFS_EMSDK',ROOT/'.build-tools/emsdk'))/'upstream/bin/wasm-dis'),str(wasm)],text=True)
  def body(prefix):
   at=wat.find(prefix)
   return '' if at<0 else wat[at:wat.find('\n (func ',at+8)]
  receive=body(' (func $"net1::Transport::receive(')
  expression=r'\(i32.store8\s+\(i32.const (\d+)\)\s+\(i32.const 1\)\s*\)'
  if receive:
   matches=re.findall(expression,receive);assert len(matches)==1,(binary,matches)
   ready=int(matches[0]);assert '(i32.const 8)' in receive
  else:
   message=body(' (func $"net1::messageCallback(')
   startup_at=wat.find(' (func $"win32::Packer<int, void, int (*)(win32::WinApplication*, x86::CPU&, unsigned int, win32::Packed<void>), &net1::startup(')
   assert startup_at>=0,binary
   startup=wat[startup_at:wat.find('\n (func ',startup_at+8)]
   stores=set(re.findall(expression,message));loads=set(re.findall(r'\(i32.load8_u\s+\(i32.const (\d+)\)\s*\)',startup))
   matches=stores & loads;assert len(matches)==1,(binary,matches)
   ready=int(matches.pop());receive=message
  assert re.search(r'\(i64.load\s+\(i32.const '+str(ready-8)+r'\)',receive),(binary,'revision layout')
  metadata[str(binary)]={'executable':str(binary),'jsSHA256':sha(binary),'wasmSHA256':sha(wasm),'readyAddress':ready,'stateEvidence':'Original Ready store in disassembled receive or inlined callback, startup read when inlined; original revision load verified at ready-8','family':'paired' if case['family']=='paired' else 'sdk'}
 case['binaryIdentity']=metadata[str(binary)]
 case['fixtureSHA256']=sha((ROOT/case['fixture'])/'net2h_fixture.h')
(out/'plan.json').write_text(json.dumps(cases,indent=2)+'\n')
results=[]
for index,case in enumerate(cases,1):
 trace=out/(case['name']+'-trace');trace.mkdir()
 spec={**case['binaryIdentity'],'traceDirectory':str(trace),'case':case['name'],'n':case['n'],'scenario':case['scenario']}
 specfile=trace/'spec.json';specfile.write_text(json.dumps(spec,indent=2)+'\n')
 env={**os.environ,'NFS_READY_TRACE':str(trace),'NFS_NET4E6C_TRACE_SPEC':str(specfile),
 'NODE_OPTIONS':'--require="'+str(ROOT/'experiments/net4d5b/ready_trace.cjs')+'" --require="'+str(ROOT/'experiments/net4e6c/ready_trace.cjs')+'"'}
 p=subprocess.run(case['command'],cwd=ROOT,env=env,capture_output=True,text=True)
 (trace/'controller.stdout').write_text(p.stdout);(trace/'controller.stderr').write_text(p.stderr)
 row={**case,'index':index,'exit':p.returncode,'trace':str(trace)};results.append(row)
 (out/'results.json').write_text(json.dumps(results,indent=2)+'\n')
 print(index,case['name'],p.returncode,flush=True)
 if p.returncode:
  (out/'first-failure.json').write_text(json.dumps(row,indent=2)+'\n');sys.exit(1)
