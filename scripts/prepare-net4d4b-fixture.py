#!/usr/bin/env python3
"""Separate Loading15/16 candidate on the audited native source-loop fixture."""
import argparse,json,runpy
from pathlib import Path
from modern_inputs import fingerprint
ROOT=Path(__file__).resolve().parents[1]
if __name__=='__main__':
 p=argparse.ArgumentParser(description=__doc__)
 for name in ['game','binary','output']:p.add_argument('--'+name,type=Path,required=True)
 a=p.parse_args()
 runpy.run_path(str(ROOT/'scripts/prepare-net4d4a-fixture.py'),run_name='__main__')
 path=a.output/'net2h_fixture.h';text=path.read_text()
 for pc in [0x49bb07,0x49bb83]:
  old=f'net1::BarrierCallScope net2i_scope(app,cpu,0x{pc:x});'
  assert text.count(old)==2
  text=text.replace(old,f'net4d4b::Scope net4d4b_scope(app,cpu,0x{pc:x});')
 assert text.count('net4d3::admit(app,cpu,')==2
 text=text.replace('net4d3::admit(app,cpu,','net4d4b::admit(app,cpu,')
 text=text.replace('net4d3::checkpoint(app,cpu,','net4d4b::checkpoint(app,cpu,')
 path.write_text(text)
 manifest=a.output/'evidence.json';info=json.loads(manifest.read_text())
 info.update(generatedHeader=fingerprint(path),wrapper=fingerprint(Path(__file__)),loadingPolicy=fingerprint(ROOT/'experiments/net4d4b/admission.h'),scope='Original source component; new admission ONLY 15/16, not 17+ or whole Loading')
 manifest.write_text(json.dumps(info,indent=2)+'\n')
