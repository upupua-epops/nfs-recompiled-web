#!/usr/bin/env python3
"""Isolated NET-4D2 fixture overlay; never patches production admission."""
import argparse,importlib.util,json
from pathlib import Path
from modern_inputs import fingerprint
ROOT=Path(__file__).resolve().parents[1]
if __name__=='__main__':
 p=argparse.ArgumentParser(description=__doc__)
 for name in ['game','binary','output']:p.add_argument('--'+name,type=Path,required=True)
 args=p.parse_args()
 spec=importlib.util.spec_from_file_location('frontend',ROOT/'scripts/prepare-net4d1b-fixture.py');m=importlib.util.module_from_spec(spec);spec.loader.exec_module(m);m.main()
 header=args.output/'net2h_fixture.h';text=header.read_text()
 assert text.count('net1::BarrierCallScope net2i_scope')==2
 text=text.replace('net1::BarrierCallScope net2i_scope','net4d2::CallScope net2i_scope')
 assert text.count('net1::barrierAdmission(app,cpu,')==2
 text=text.replace('net1::barrierAdmission(app,cpu,','net4d2::admit(app,cpu,')
 for pc in [0x4a60e0,0x4a6c8b,0x4a6b60,0x4a6b67]:
  anchor=f'    // {pc:08x} ';assert text.count(anchor)==1
  text=text.replace(anchor,f'    net4d2::checkpoint(app,cpu,0x{pc:x});\n'+anchor)
 header.write_text(text)
 info=args.output/'evidence.json';data=json.loads(info.read_text());data.update(generatedHeader=fingerprint(header),wrapper=fingerprint(Path(__file__)),scope='NET-4D2 test-only HOST readiness admission, default disabled',policy=fingerprint(ROOT/'experiments/net4d2/admission.h'));info.write_text(json.dumps(data,indent=2)+'\n')
