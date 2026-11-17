#!/usr/bin/env python3
"""Extend the existing native component fixture with passive witnesses only."""
from pathlib import Path
import argparse,hashlib,json,re,shutil,importlib.util
root=Path(__file__).resolve().parents[1];spec=importlib.util.spec_from_file_location('p_profile',root/'scripts/prepare-net4e12p-profile.py');p=importlib.util.module_from_spec(spec);spec.loader.exec_module(p)
a=argparse.ArgumentParser();a.add_argument('--source',type=Path,required=True);a.add_argument('--output',type=Path,required=True);args=a.parse_args();assert not args.output.exists()
manifest=json.loads((args.source/'evidence.json').read_text())
for k,n in [('generatedHeader','net2h_fixture.h'),('control','net4d4a_control.h'),('mappedImage','guest-image.bin')]:assert hashlib.sha256((args.source/n).read_bytes()).hexdigest()==manifest[k]['sha256']
shutil.copytree(args.source,args.output);f=args.output/'net2h_fixture.h';s=f.read_text();covered=[]
for part,functions in p.SCOPES.items():
 for fn,lane in functions:
  pat=r'(^inline void Methods::sub_'+fn+r'\([^\n]*\)\n\{\n)'
  s,n=re.subn(pat,lambda m:m[1]+f'    net4e12p::Scope net4e12p_scope(app,cpu,0x{fn},{lane});\n',s,flags=re.M)
  if n:covered.append(fn)
for part,points in p.POINTS.items():
 for pc,lane,stage in points:
  anchor='    // 00'+pc+' '
  if anchor in s:s=s.replace(anchor,f'    net4e12p::checkpoint(app,cpu,0x{pc},{lane},{stage});\n'+anchor)
# Literal native CS import context in the same available original functions.
for fn in ['4c55a0','4c61e0','4c60c0','4f6640','4f7030']:
 begin=re.search(r'^inline void Methods::sub_'+fn+r'\([^\n]*\)\n\{',s,re.M)
 if not begin:continue
 end=s.find('\ninline void Methods::',begin.end());end=len(s) if end<0 else end
 body=s[begin.start():end]
 body=re.sub(r'(    // ([0-9a-f]{8})  ff15(?:b8445300|88455300)[^\n]*\n    cpu.ip = [^\n]*\n    cpu.esp -= 4;\n    app->dynamic_call\(cpu.ip, cpu\);\n    if \(cpu.terminate\) return;\n)',lambda m:'    { net4e12p::CsSite net4e12p_cs(0x'+m[2]+');\n'+m[1]+'    }\n',body)
 s=s[:begin.start()]+body+s[end:]
f.write_text(s)
f=args.output/'net4d4a_control.h';s=f.read_text();needle=' net2h::installNative(app);net1::install(*app);';assert s.count(needle)==1
s=s.replace(needle,' net4e12p::Session diagnostics(app);net4e12p::arm(); // diagnostic switch only, NOT a synthetic Esc\n'+needle);f.write_text(s)
for k,n in [('generatedHeader','net2h_fixture.h'),('control','net4d4a_control.h')]:manifest[k]['sha256']=hashlib.sha256((args.output/n).read_bytes()).hexdigest()
manifest['net4e12p']={'passiveScopes':covered,'arming':'explicit component diagnostic mode, not native Pause/Continue or an Esc event','scriptSHA256':hashlib.sha256(Path(__file__).read_bytes()).hexdigest()};(args.output/'evidence.json').write_text(json.dumps(manifest,indent=2)+'\n')
