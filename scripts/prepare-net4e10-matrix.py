#!/usr/bin/env python3
"""Rebuild the 11 original matrix executables separately with atomic socket setup."""
from pathlib import Path
import json,subprocess,sys,hashlib
ROOT=Path(__file__).resolve().parents[1]
out=Path(sys.argv[1]).resolve();resume=len(sys.argv)>2 and sys.argv[2]=='--resume';assert out.is_relative_to(ROOT/'local') and (resume or not out.exists());out.mkdir(parents=True,exist_ok=resume)
inputs={n:hashlib.sha256((ROOT/n).read_bytes()).hexdigest() for n in ['experiments/net1/guest.cpp','experiments/net1/websocket_init.h']}
if (out/'inputs.json').exists():assert json.loads((out/'inputs.json').read_text())==inputs,'Source changed: use a new build campaign'
else:(out/'inputs.json').write_text(json.dumps(inputs,indent=2)+'\n')
old=json.loads((ROOT/'local/net4e6c-review-v1/network/plan.json').read_text());mapping=json.loads((out/'mapping.json').read_text()) if resume and (out/'mapping.json').exists() else {};results=json.loads((out/'builds.json').read_text()) if resume else []
for c in old:
 binary=(ROOT/c['binary']).resolve()
 if str(binary) in mapping:
  record=mapping[str(binary)];candidate=Path(record['binary']);assert hashlib.sha256(candidate.read_bytes()).hexdigest()==record['candidateJS'] and hashlib.sha256(candidate.with_suffix('.wasm').read_bytes()).hexdigest()==record['candidateWASM'];continue
 cache={}
 for line in (binary.parent/'CMakeCache.txt').read_text().splitlines():
  if not line or line.startswith(('#','//')) or '=' not in line:continue
  key,val=line.split('=',1);name,kind=key.split(':',1)
  if kind in ['BOOL','STRING','PATH','FILEPATH','UNINITIALIZED']:cache[name]=(kind,val)
 dest=ROOT/'build'/('net4e10-matrix-'+binary.parent.name)
 if dest.exists() and (dest/'CMakeCache.txt').exists() and 'CMAKE_CXX_COMPILER:FILEPATH=/usr/bin/c++' in (dest/'CMakeCache.txt').read_text():dest=dest.with_name(dest.name+'-sdk-v1')
 assert resume or not dest.exists(),dest
 # HOME_DIRECTORY is INTERNAL; read it explicitly without changing the old cache.
 home=next(x.split('=',1)[1] for x in (binary.parent/'CMakeCache.txt').read_text().splitlines() if x.startswith('CMAKE_HOME_DIRECTORY:'))
 args=['cmake','-S',home,'-B',str(dest),'-G','Ninja']
 for name,(kind,val) in cache.items():
  if name.startswith(('CMAKE_','FETCHCONTENT_')) and name not in ['CMAKE_BUILD_TYPE','CMAKE_TOOLCHAIN_FILE','CMAKE_CROSSCOMPILING_EMULATOR']:continue
  if name.endswith(('_BINARY_DIR','_SOURCE_DIR','_IS_TOP_LEVEL')):continue
  args.append(f'-D{name}:{kind}={val}')
 for stage,cmd in [('configure',args),('build',['cmake','--build',str(dest),'--parallel','2'])]:
  with (out/(binary.parent.name+'-'+stage+'-'+str(len(results))+'.log')).open('w') as f:p=subprocess.run(cmd,cwd=ROOT,stdout=f,stderr=subprocess.STDOUT)
  results.append({'old':str(binary),'stage':stage,'command':cmd,'exit':p.returncode});(out/'builds.json').write_text(json.dumps(results,indent=2)+'\n');print(binary.parent.name,stage,p.returncode,flush=True)
  if p.returncode:raise SystemExit(p.returncode)
 candidate=dest/binary.name;mapping[str(binary)]={'binary':str(candidate),'originalJS':hashlib.sha256(binary.read_bytes()).hexdigest(),'originalWASM':hashlib.sha256(binary.with_suffix('.wasm').read_bytes()).hexdigest(),'candidateJS':hashlib.sha256(candidate.read_bytes()).hexdigest(),'candidateWASM':hashlib.sha256(candidate.with_suffix('.wasm').read_bytes()).hexdigest()}
 (out/'mapping.json').write_text(json.dumps(mapping,indent=2)+'\n')
assert len(mapping)==11
