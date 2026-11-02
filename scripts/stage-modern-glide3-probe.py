#!/usr/bin/env python3
"""Stage only the isolated context probe under an existing functional build.

Does not overwrite a preview or modify the functional HTML/JS/WASM/data.
Run after a successful experimental build; retain source/artifact provenance.
"""
import argparse
import json
from pathlib import Path
import shutil
import sys

ROOT=Path(__file__).resolve().parents[1]
sys.path.insert(0,str(ROOT/'scripts'))
from modern_inputs import fingerprint
from modern_glide3 import verify_generation

def main():
    p=argparse.ArgumentParser(description=__doc__)
    p.add_argument('--build',type=Path,required=True)
    p.add_argument('--served-directory',type=Path,required=True)
    p.add_argument('--generation',type=Path,required=True)
    p.add_argument('--id',required=True)
    args=p.parse_args()
    if not args.id.replace('-','').replace('_','').isalnum():p.error('Unsafe build ID')
    root=args.served_directory.resolve();build=args.build.resolve();generation=args.generation.resolve()
    if not root.is_relative_to(ROOT/'build') or not build.is_relative_to(ROOT/'build'):p.error('Only ignored project build directories')
    verify_generation(generation)
    original=json.loads((root/'build-info.json').read_text())
    before={name:fingerprint(root/name) for name in original['artifacts']}
    if before!=original['artifacts']:raise ValueError('Functional build hashes mismatch')
    cache=(build/'CMakeCache.txt').read_text()
    if 'GLIDE3_PROBE_ID:STRING='+args.id+'\n' not in cache:raise ValueError('Build ID does not match configured compilation')
    compiled=list((ROOT/'experiments/modern-glide3').glob('*.h'))+[ROOT/'experiments/modern-glide3/loader_harness.cpp',ROOT/'experiments/modern-glide3/CMakeLists.txt']
    if any(path.stat().st_mtime_ns>(build/'modern_glide3_loader.wasm').stat().st_mtime_ns for path in compiled):
        raise ValueError('Experimental source newer than WASM; rebuild before staging')
    destination=root/'glide3-context-preview'/args.id
    destination.mkdir(parents=True,exist_ok=False)
    artifacts={}
    for name in ('modern_glide3_loader.js','modern_glide3_loader.wasm','modern_glide3_loader.js.symbols'):
        shutil.copyfile(build/name,destination/name);artifacts[name]=fingerprint(destination/name)
    template=ROOT/'experiments/modern-glide3/preview.html'
    (destination/'index.html').write_text(template.read_text().replace('@@BUILD_ID@@',args.id))
    sources=sorted((ROOT/'experiments/modern-glide3').glob('*'))
    sources += [ROOT/'scripts/glide3_harness.py',ROOT/'scripts/modern_glide3.py',ROOT/'scripts/generate-modern-glide3.py',Path(__file__)]
    sources += [ROOT/'scripts/generate-video-selection-probe.py',ROOT/'src/nfs3hp/web_video_modes.cpp',ROOT/'src/nfs3hp/web_video_modes.h']
    fixture=Path(next(line.split('=',1)[1] for line in cache.splitlines() if line.startswith('GLIDE3_VIDEO_MENU_FIXTURE:INTERNAL=')))
    if not fixture.exists() or fixture.stat().st_mtime_ns>(build/'modern_glide3_loader.wasm').stat().st_mtime_ns:
        raise ValueError('Video fixture absent/newer than WASM; rebuild')
    metadata={'id':args.id,'scope':'Isolated real WebGL2/context/THRASH probe; no game main',
              'functionalBuildUnchanged':original['id'],'artifacts':artifacts,
              'sources':{str(x.relative_to(ROOT)):fingerprint(x) for x in sources if x.is_file()},
              'generationManifest':fingerprint(generation/'generation-info.json')}
    core=next(line.split('=',1)[1] for line in cache.splitlines() if line.startswith('NFS_EXISTING_CORE:FILEPATH='))
    metadata['coreArchive']=fingerprint(Path(core))
    metadata['videoMenuFixture']=fingerprint(fixture)
    witness=next((line.split('=',1)[1] for line in cache.splitlines() if line.startswith('GLIDE3_RASTER_WITNESS_DIRECTORY:PATH=')),None)
    if witness:
        fixture=Path(witness)/'recorded_sky.h'
        if fixture.stat().st_mtime_ns>(build/'modern_glide3_loader.wasm').stat().st_mtime_ns:raise ValueError('Recorded fixture newer than WASM')
        metadata['recordedWitnessFixture']={'path':str(fixture.relative_to(ROOT)),'fingerprint':fingerprint(fixture),
            'scope':'User-log-derived triangle replay, not an original resource or complete frame'}
    (destination/'probe-info.json').write_text(json.dumps(metadata,indent=2)+'\n')
    assert before=={name:fingerprint(root/name) for name in before}
    print('http://127.0.0.1:8001/'+str(destination.relative_to(root))+'/index.html')

if __name__=='__main__':main()
