#!/usr/bin/env python3
"""Read-only pre-Runtime8 witnesses over the unchanged NET-4E12N policy."""
from pathlib import Path
import argparse,importlib.util,json,re,shutil
from modern_inputs import fingerprint,require_ignored_destination
ROOT=Path(__file__).resolve().parents[1]
spec=importlib.util.spec_from_file_location('n_base',ROOT/'scripts/prepare-net4e12n-profile.py');base=importlib.util.module_from_spec(spec);spec.loader.exec_module(base)
SCOPES={27:[('4a60e0',2),('4a6a10',6)],30:[('4c48d0',0),('4c55a0',0),('4c4d80',0),('4c4be0',0),('4c61e0',4),('4c60c0',4)],42:[('4f7030',3),('4f6640',7)]}
POINTS={30:[('4c4e1b',0,4),('4c4e20',0,5)],27:[('4a645e',4,4)],42:[('4f6746',7,4),('4f6749',7,5),('4f6769',7,6),('4f676e',7,7),('4f70d6',3,4),('4f70db',3,5)]}
def adapt(s,part):
 for fn,lane in SCOPES.get(part,[]):
  pattern=r'(^void Application::sub_'+fn+r'\([^\n]*\)\n\{\n)';s,n=re.subn(pattern,lambda m:m[1]+f'    net4e12p::Scope net4e12p_scope(app,cpu,0x{fn},{lane});\n',s,flags=re.M);assert n==1,fn
 for pc,lane,stage in POINTS.get(part,[]):
  anchor='    // 00'+pc+' ';assert s.count(anchor)==1,pc;s=s.replace(anchor,f'    net4e12p::checkpoint(app,cpu,0x{pc},{lane},{stage});\n'+anchor)
 if part==30:
  call='    // 004c566d  e86e0afeff             -call 0x4a60e0\n    cpu.esp -= 4;\n    sub_4a60e0(app, cpu);\n    if (cpu.terminate) return;\n';assert s.count(call)==1
  s=s.replace(call,'    { net4e12p::Scope net4e12p_send_site(app,cpu,0x4c566d,1);\n'+call+'    }\n')
 # Explicit context for the original CS imports in the audited functions.
 for fn in (['4c55a0','4c61e0','4c60c0'] if part==30 else ['4f6640','4f7030'] if part==42 else []):
  begin=re.search(r'^void Application::sub_'+fn+r'\([^\n]*\)\n\{',s,re.M);assert begin
  end=s.find('\nvoid Application::',begin.end());end=len(s) if end<0 else end
  body=s[begin.start():end]
  pattern=r'(    // ([0-9a-f]{8})  ff15(?:b8445300|88455300)[^\n]*\n    cpu.ip = [^\n]*\n    cpu.esp -= 4;\n    app->dynamic_call\(cpu.ip, cpu\);\n    if \(cpu.terminate\) return;\n)'
  body,n=re.subn(pattern,lambda m:'    { net4e12p::CsSite net4e12p_cs(0x'+m[2]+');\n'+m[1]+'    }\n',body);assert n>0,fn
  s=s[:begin.start()]+body+s[end:]
 return '#include "net4e12p/observe.h"\n'+s.replace('net4e12n::checkpoint(app,cpu,','net4e12p::priorCheckpoint(app,cpu,')
SOURCES=['experiments/net4e12p/state.h','experiments/net4e12p/observe.h','include/lib/nativewaitaudit.h','src/lib/mutex.cpp','src/lib/winapi/kernel32.cpp','src/lib/winapp.cpp','src/lib/pauseaudit.cpp']
def inputs():return {p:fingerprint(ROOT/p) for p in SOURCES+['scripts/prepare-net4e12p-profile.py']}
def verify(p):
 info=base.verify(p)
 if info.get('net4e12pInputs')!=inputs():raise ValueError('Passive diagnostic inputs changed; create a new profile')
 return info
if __name__=='__main__':
 p=argparse.ArgumentParser();p.add_argument('--source',type=Path);p.add_argument('--output',type=Path);p.add_argument('--verify',type=Path);a=p.parse_args()
 if a.verify:verify(a.verify)
 else:
  info=base.verify(a.source);out=require_ignored_destination(a.output);shutil.copytree(a.source,out)
  for part in [27,30,42]:
   name=f'nfs3hp.{part}.cpp';(out/name).write_text(adapt((a.source/name).read_text(),part));info['files'][name]=fingerprint(out/name)
  info['net4e12pInputs']=inputs();info['net4e12pScope']='Passive pre-Runtime8 CS/send/callback/world/ESC witnesses; no admission changes'
  (out/'evidence.json').write_text(json.dumps(info,indent=2)+'\n');verify(out);print(out)
