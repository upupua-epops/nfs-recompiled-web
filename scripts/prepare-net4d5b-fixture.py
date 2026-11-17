#!/usr/bin/env python3
"""Separate common Loading admission fixture, native functions and caller fragments only."""
import argparse,json,runpy
from pathlib import Path
from modern_inputs import fingerprint
ROOT=Path(__file__).resolve().parents[1]
if __name__=='__main__':
 p=argparse.ArgumentParser(description=__doc__)
 for name in ['game','binary','output']:p.add_argument('--'+name,type=Path,required=True)
 a=p.parse_args();runpy.run_path(str(ROOT/'scripts/prepare-net4d5a-fixture.py'),run_name='__main__')
 h=a.output/'net2h_fixture.h';text=h.read_text()
 for pc in [0x49bb07,0x49bb83,0x49bc3b,0x49bc5c,0x49acea,0x474cae,0x4c5f05,0x4c5f9e,0x4c6429,0x4c64c8]:
  old=f'net4d4b::Scope net4d4b_scope(app,cpu,0x{pc:x});' if pc in [0x49bb07,0x49bb83] else f'net1::BarrierCallScope net2i_scope(app,cpu,0x{pc:x});'
  assert old in text,hex(pc)
  text=text.replace(old,f'net4d5b::Scope net4d5b_scope(app,cpu,0x{pc:x});')
 assert text.count('net4d4b::admit(app,cpu,')==2
 text=text.replace('net4d4b::admit(app,cpu,','net4d5b::admit(app,cpu,').replace('net4d5a::checkpoint(app,cpu,','net4d5btest::checkpoint(app,cpu,')
 h.write_text(text)
 m=a.output/'evidence.json';d=json.loads(m.read_text());d.update(generatedHeader=fingerprint(h),wrapper=fingerprint(Path(__file__)),commonPolicy=fingerprint(ROOT/'experiments/net4d5b/admission.h'),observer=fingerprint(ROOT/'experiments/net4d5b/harness_observer.h'),scope='Common ten-site Loading candidate; native component coverage, not whole game Loading')
 m.write_text(json.dumps(d,indent=2)+'\n')
