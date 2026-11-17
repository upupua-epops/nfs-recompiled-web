#!/usr/bin/env python3
"""Separate NET-4D2B fixture; preserve the original HOST candidate and production."""
import argparse
import json
import runpy
from pathlib import Path
from modern_inputs import fingerprint

ROOT = Path(__file__).resolve().parents[1]

if __name__ == '__main__':
    parser = argparse.ArgumentParser(description=__doc__)
    for name in ['game', 'binary', 'output']:
        parser.add_argument('--'+name, type=Path, required=True)
    args = parser.parse_args()
    runpy.run_path(str(ROOT/'scripts/prepare-net4d2-fixture.py'), run_name='__main__')
    header = args.output/'net2h_fixture.h'
    text = header.read_text()
    for old, new in [('net4d2::CallScope net2i_scope', 'net4d2b::CallScope net2i_scope'),
                     ('net4d2::admit(app,cpu,', 'net4d2b::admit(app,cpu,')]:
        assert text.count(old) == 2
        text = text.replace(old, new)
    for pc in [0x4a6c40, 0x4a6ccd, 0x4a6c12, 0x4a6c19, 0x4a6c33, 0x4a6c38]:
        anchor = f'    // {pc:08x} '
        assert text.count(anchor) == 1
        text = text.replace(anchor, f'    net4d2b::checkpoint(app,cpu,0x{pc:x});\n'+anchor)
    header.write_text(text)
    manifest = args.output/'evidence.json'
    info = json.loads(manifest.read_text())
    info.update(generatedHeader=fingerprint(header), wrapper=fingerprint(Path(__file__)),
                hostPolicy=fingerprint(ROOT/'experiments/net4d2/admission.h'),
                policy=fingerprint(ROOT/'experiments/net4d2b/admission.h'),
                coverage='Whole native sub_49abd0 after original frontend preparation; two readiness calls only',
                scope='NET-4D2B harness-only HOST plus second-call CLIENT admission; default disabled')
    manifest.write_text(json.dumps(info, indent=2)+'\n')
