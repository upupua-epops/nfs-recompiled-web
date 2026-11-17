#!/usr/bin/env python3
"""Reuse the native HOST9 fixture to verify CLIENT1 fallback without a fabricated pause."""
import argparse,json,shutil
from pathlib import Path
from modern_inputs import fingerprint,require_ignored_destination
ROOT=Path(__file__).resolve().parents[1]
if __name__=='__main__':
 p=argparse.ArgumentParser(description=__doc__);p.add_argument('--source',type=Path,required=True);p.add_argument('--output',type=Path,required=True);a=p.parse_args()
 info=json.loads((a.source/'evidence.json').read_text())
 for key,name in [('generatedHeader','net2h_fixture.h'),('control','net4d4a_control.h'),('mappedImage','guest-image.bin')]:assert fingerprint(a.source/name)==info[key]
 out=require_ignored_destination(a.output);shutil.copytree(a.source,out)
 h=out/'net2h_fixture.h';s=h.read_text();assert s.count('net4e4::pendingAdmission(app,cpu,')==2
 s=s.replace('net4e4::pendingAdmission(app,cpu,','net4e6::pendingAdmission(app,cpu,');h.write_text(s)
 info.update(generatedHeader=fingerprint(h),net4e6Policy=fingerprint(ROOT/'experiments/net4e6/admission.h'),wrapper=fingerprint(Path(__file__)),scope='Native Loading through CLIENT1 fallback; not a native pause/Continue replay')
 (out/'evidence.json').write_text(json.dumps(info,indent=2)+'\n');print(out)
