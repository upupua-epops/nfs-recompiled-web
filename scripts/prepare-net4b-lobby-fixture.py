#!/usr/bin/env python3
"""Pinned whole original network functions; explicit fatal UI/heap boundaries."""
import argparse,importlib.util,json,re,sys
from pathlib import Path
from modern_inputs import fingerprint
ROOT=Path(__file__).resolve().parents[1]
def main(extra_functions=(), extra_hooks=()):
 p=argparse.ArgumentParser(description=__doc__)
 for name in ['game','binary','output']:p.add_argument('--'+name,type=Path,required=True)
 a=p.parse_args();spec=importlib.util.spec_from_file_location('base',ROOT/'scripts/prepare-net2h-paired-fixture.py');m=importlib.util.module_from_spec(spec);spec.loader.exec_module(m)
 functions={}
 for file in a.game.glob('nfs3hp.*.cpp'):
  text=file.read_text()
  for hit in re.finditer(r'void Application::sub_([0-9a-f]+)\(',text):functions[int(hit[1],16)]=text[hit.start():text.index('\n}\n',hit.end())+3]
 selected={fn for fn in functions if 0x48eb90<=fn<0x48f1f0 or 0x49e000<=fn<0x49f800 or 0x4f4b00<=fn<0x4f7a00 or 0x4a6000<=fn<0x4a7000 or fn in [0x49a490,0x49a520,0x49aa80,0x49b2b0,0x49b310,0x49a4d0,0x43fd10]}
 selected.update({0x533df0,0x4f1c70})
 selected.update(extra_functions)
 boundaries={0x4e1620,0x4e1890,0x401010,0x444be0}
 while True:
  old=set(selected)
  for fn in list(selected):
   for callee in re.findall(r'sub_([0-9a-f]+)\(app, cpu\)',functions[fn])+re.findall(r'[-+]?(?:mov|push) [^\n]*?0x([0-9a-f]+)',functions[fn]):
    target=int(callee,16)
    if target in functions and target not in boundaries and (target>=0x49a000 or 0x48eb90<=target<0x48f1f0 or 0x42d700<=target<0x42dd00 or target in [0x42d790,0x42d7f0,0x436c40,0x436cf0,0x42db70,0x42daf0]):selected.add(target)
  if selected==old:break
 m.FUNCTIONS=selected;m.CALLS=[];m.CLIENT_CALLS={};m.HOOKS={0x49e6e8,0x49e800,0x49ef95,0x49e929,0x4a6440,0x49f4b0,0x4a68d0,0x4a66c0,0x49ecf0,0x4f6746,0x4a645e,0x49e91f,0x49e970,0x4a69be}
 m.HOOKS.update(extra_hooks)
 m.generate(a.game,a.binary,a.output)
 header=a.output/'net2h_fixture.h';text=header.read_text()
 from importlib.util import spec_from_file_location,module_from_spec
 spec=spec_from_file_location('address_adapter',ROOT/'scripts/prepare-net1-address-profile.py');adapter=module_from_spec(spec);spec.loader.exec_module(adapter)
 text=text.replace('inline void Methods::','inline void Application::')
 text=adapter.adapt_socket_setup(adapter.adapt_converter(text))
 text=text.replace('inline void Application::','inline void Methods::')
 ctor=(a.game/'nfs3hp.cpp').read_text()
 includes='\n'.join(dict.fromkeys(re.findall(r'^#include <winapi/[^>]+>',ctor,re.M)))
 sys.path.insert(0,str(ROOT/'disasm'));import pefile
 pe=pefile.PE(str(a.binary))
 tokens={name:int(address,16) for address,name in re.findall(r'registerMethod\(0x([0-9a-f]+), \{"([^"]+)"',ctor)}
 iat=[]
 for dll in pe.DIRECTORY_ENTRY_IMPORT:
  for imp in dll.imports:
   if imp.name:
    key='<'+dll.dll.decode().split('.')[0].lower()+'>'+imp.name.decode()
    if key in tokens:iat.append(f'app->getMemory<uint32_t>(0x{imp.address:x})=0x{tokens[key]:x};')
 registrations=[row for row in re.findall(r'^    registerMethod\(0x[0-9a-f]+, \{"<[^\n]+',ctor,re.M) if '&win32::Wrapper<' in row]
 extra='\n'+includes+'\nnamespace net2h {\ninline void installNative(WinApplication* app){\n'
 extra+='\n'.join('app->'+row.strip() for row in registrations)+'\n'+'\n'.join(iat)+'\n'
 allmethods=set(int(x,16) for x in re.findall(r'inline void Methods::sub_([0-9a-f]+)\(',text))
 extra+='\n'.join(f'app->registerMethod(0x{fn:x},{{"native lobby {fn:x}",Methods::sub_{fn:x}}});' for fn in sorted(allmethods))+'\n}\n}\n'
 text+=extra;header.write_text(text)
 info=json.loads((a.output/'evidence.json').read_text());info.update(scope='Whole original network/lobby functions; no fabricated EA records; explicit frontend inputs and allocator boundaries',generatedHeader=fingerprint(header),wrapper=fingerprint(Path(__file__)));(a.output/'evidence.json').write_text(json.dumps(info,indent=2)+'\n')
 print('Native methods',len(selected),'registered',len(allmethods))
if __name__=='__main__':main()
