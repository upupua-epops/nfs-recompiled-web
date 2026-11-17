#!/usr/bin/env python3
"""Reuse the existing component fixture to exercise the E2B -> D5B fallback."""
import argparse,json,shutil
from pathlib import Path
from modern_inputs import fingerprint,require_ignored_destination
ROOT=Path(__file__).resolve().parents[1]
if __name__=='__main__':
 p=argparse.ArgumentParser(description=__doc__);p.add_argument('--source',type=Path,required=True);p.add_argument('--output',type=Path,required=True);a=p.parse_args()
 info=json.loads((a.source/'evidence.json').read_text())
 for key,name in [('generatedHeader','net2h_fixture.h'),('control','net4d4a_control.h'),('mappedImage','guest-image.bin')]:assert fingerprint(a.source/name)==info[key]
 out=require_ignored_destination(a.output);shutil.copytree(a.source,out)
 h=out/'net2h_fixture.h';s=h.read_text();assert s.count('net4d5b::admit(app,cpu,')==2
 s=s.replace('net4d5b::admit(app,cpu,','net4e2b::admit(app,cpu,')
 old='net1::BarrierCallScope net2i_scope(app,cpu,0x4c56c7,net1::barriers::CallKind::Runtime8);';assert s.count(old)==1
 s=s.replace(old,'net4e2b::Scope net4e2b_scope(app,cpu,0x4c56c7);');h.write_text(s)
 info.update(generatedHeader=fingerprint(h),net4e2bPolicy=fingerprint(ROOT/'experiments/net4e2b/admission.h'),wrapper=fingerprint(Path(__file__)),scope='Real native Loading component regressions through E2B fallback; no Runtime8 reachability claim')
 (out/'evidence.json').write_text(json.dumps(info,indent=2)+'\n');print(out)
