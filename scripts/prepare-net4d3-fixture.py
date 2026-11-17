#!/usr/bin/env python3
"""NET-4D3 uses the actual experimental runtime header, not harness admission."""
import argparse,json,runpy
from pathlib import Path
from modern_inputs import fingerprint
ROOT=Path(__file__).resolve().parents[1]
if __name__=='__main__':
 p=argparse.ArgumentParser(description=__doc__)
 for name in ['game','binary','output']:p.add_argument('--'+name,type=Path,required=True)
 a=p.parse_args()
 runpy.run_path(str(ROOT/'scripts/prepare-net4d2b-fixture.py'),run_name='__main__')
 path=a.output/'net2h_fixture.h';text=path.read_text()
 text=text.replace('net4d2b::CallScope','net4d3::Scope').replace('net4d2b::admit','net4d3::admit').replace('net4d2::checkpoint','net4d3::checkpoint').replace('net4d2b::checkpoint','net4d3::checkpoint')
 path.write_text(text)
 manifest=a.output/'evidence.json';info=json.loads(manifest.read_text());info.update(generatedHeader=fingerprint(path),policy=fingerprint(ROOT/'experiments/net4d3/admission.h'),wrapper=fingerprint(Path(__file__)),scope='Actual NET-4D3 policy with test main-entry binding; original whole readiness Start')
 manifest.write_text(json.dumps(info,indent=2)+'\n')
