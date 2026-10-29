#!/usr/bin/env python3
"""Copy an existing verified Modern staging tree to a NEW fog-menu derivative."""
import argparse
import json
import shutil
from pathlib import Path
from modern_inputs import fingerprint,require_ignored_destination
from fog_menu_resources import adapt_tree

p=argparse.ArgumentParser(description=__doc__)
p.add_argument('--source',type=Path,required=True);p.add_argument('--output',type=Path,required=True)
a=p.parse_args();output=require_ignored_destination(a.output);source=a.source.resolve()
if not (source/'modern-layer.json').is_file() or (source/'web-fog-menu.json').exists():p.error('Use an unmodified Modern staging tree')
manifest=json.loads((source/'asset-manifest.json').read_text())
for row in manifest:
    if fingerprint(source/row['path'])!={k:row[k] for k in ('size','sha256')}:raise ValueError('Input asset mismatch: '+row['path'])
if any(path.is_symlink() for path in source.rglob('*')):raise ValueError('Input symlink')
shutil.copytree(source,output)
adapt_tree(output)
assets=[{'path':f.relative_to(output).as_posix(),**fingerprint(f)} for f in sorted(output.rglob('*')) if f.is_file() and f.name!='asset-manifest.json']
(output/'asset-manifest.json').write_text(json.dumps(assets,indent=2)+'\n')
print('FOG-MENU-STAGING-PASS:',output,'nine derived resources; originals retained')
