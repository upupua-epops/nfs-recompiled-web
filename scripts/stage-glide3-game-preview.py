#!/usr/bin/env python3
"""Fingerprint and stage a NEW opt-in preview beneath the functional server."""
import argparse
import json
from pathlib import Path
import shlex
import shutil
import subprocess
from modern_inputs import fingerprint,verify_generation
from modern_glide3 import verify_generation as verify_driver

ROOT=Path(__file__).resolve().parents[1]
def main():
    p=argparse.ArgumentParser(description=__doc__)
    p.add_argument('--storage-probe',action='store_true',help='Stage isolated synthetic IDBFS tests under this new preview')
    p.add_argument('--build',type=Path,required=True);p.add_argument('--served-directory',type=Path,required=True)
    a=p.parse_args();build=a.build.resolve();server=a.served_directory.resolve()
    if not build.is_relative_to(ROOT/'build') or not server.is_relative_to(ROOT/'build'):p.error('Ignored build directories only')
    original=json.loads((server/'build-info.json').read_text())
    for name,expected in original['artifacts'].items():assert fingerprint(server/name)==expected,name
    cache={line.split(':')[0]:line.split('=',1)[1] for line in (build/'CMakeCache.txt').read_text().splitlines() if ':' in line and '=' in line and not line.startswith('//')}
    assert cache['NFS_GLIDE3_GAME_PREVIEW']=='ON'
    persistent=cache.get('NFS_GLIDE3_PERSISTENT_STORAGE')=='ON'
    net1=cache.get('NFS_NET1')=='ON'
    net3=cache.get('NFS_NET3_AUTOMATIC_ROLE')=='ON'
    if net1:
        assert not persistent,'NET-1 must not mount user databases'
    game=Path(cache['NFS3_MODERN_DISASSEMBLY_DIR']);driver=Path(cache['NFS_GLIDE3_GENERATED_DIR'])
    verify_generation(game);verify_driver(driver)
    bid=(build/'web-build-id.txt').read_text().strip();assert bid in (build/'nfs3hp.html').read_text()
    sources={}
    dependencies=set();active=False
    for line in subprocess.check_output(['ninja','-C',str(build),'-t','deps'],text=True).splitlines():
        if not line.startswith(' '):active=line.startswith(('CMakeFiles/nfs3hp.dir/','CMakeFiles/nfs_core.dir/'))
        elif active:
            candidate=Path(line.strip())
            if candidate.is_absolute() and candidate.is_file() and candidate.is_relative_to(ROOT):dependencies.add(candidate)
    for row in json.loads((build/'compile_commands.json').read_text()):
        command=shlex.split(row['command']);obj=Path(row['directory'])/command[command.index('-o')+1]
        if obj.exists() and any(part in str(obj) for part in ('CMakeFiles/nfs3hp.dir/','CMakeFiles/nfs_core.dir/')):
            source=Path(row['file']);assert source.stat().st_mtime_ns<=obj.stat().st_mtime_ns,str(source)
            sources[str(source.relative_to(ROOT))]=fingerprint(source)
    for directory in ('include','experiments/modern-glide3','src/nfs3hp'):
        for source in (ROOT/directory).rglob('*.h'):
            if source.resolve() in dependencies:
                assert source.stat().st_mtime_ns<=(build/'nfs3hp.wasm').stat().st_mtime_ns,'Compiled header newer than linked WASM: '+str(source)
            sources[str(source.relative_to(ROOT))]=fingerprint(source)
    for name in ('CMakeLists.txt','cmake/Web.cmake','experiments/modern-glide3/game_preview.html','experiments/modern-glide3/frame_capture.js','experiments/modern-glide3/log_download.js','web/fullscreen.js','web/user-storage.js','web/fog-state.js','experiments/modern-glide3/storage_profile.js','scripts/prepare-glide3-game-preview.py',str(Path(__file__).relative_to(ROOT))):sources[name]=fingerprint(ROOT/name)
    if net1:
        for source in (ROOT/'experiments/net1').glob('*'):
            if source.is_file():sources[str(source.relative_to(ROOT))]=fingerprint(source)
    for name in ('experiments/modern-glide3/game_preview.html','experiments/modern-glide3/frame_capture.js','experiments/modern-glide3/log_download.js','experiments/modern-glide3/storage_profile.js'):
        assert (ROOT/name).stat().st_mtime_ns<=(build/'nfs3hp.html').stat().st_mtime_ns,'Launcher source newer than built HTML: '+name
    artifacts={name:fingerprint(build/name) for name in ('nfs3hp.html','nfs3hp.js','nfs3hp.wasm','nfs3hp.data','nfs3hp.html.symbols')}
    result={'id':bid,'scope':'Real NFS startup with experimental Modern Glide3; no gameplay validation',
        'storage':'isolated-IDBFS-glide3' if persistent else 'temporary-MEMFS-only','storageRoot':'/nfs3-glide3-user' if persistent else None,'functionalBuildUnchanged':original['id'],'artifacts':artifacts,'sources':sources,
        'gameIntegration':json.loads((game/'glide3-integration.json').read_text()),'driverManifest':fingerprint(driver/'generation-info.json'),
        'compiledHeaderDependencies':sorted(str(path.relative_to(ROOT)) for path in dependencies if path.suffix=='.h'),
        'configuration':{'variant':'modern','profile':'glide3-game-preview','buildType':cache['CMAKE_BUILD_TYPE'],'proxyToPthread':True,'persistentStorageEnabled':persistent},
        'limits':['16MiB virtual TMU and texture edge256 provisional','Unsupported contracts remain fatal','No Windows visual parity or audible validation']}
    destination=server/'glide3-game-preview'/bid;destination.mkdir(parents=True,exist_ok=False)
    if net1:
        result['net1']={'scope':'Original TCP lobby experiment only; not an authoritative simulation server',
            'relay':'ws://127.0.0.1:8002/net1','virtualHost':'10.0.0.1','roleQuery':'netRole=host or netRole=client',
            'storage':'private temporary MEMFS; never IDBFS','pending':'Real handshake/roster/readiness require evidence'}
        if net3:
            result['net1'].update(relay='ws://127.0.0.1:8003/net1',roleQuery='optional diagnostic override; default native Create/Join selection')
            result['net3']={'scope':'Automatic transport role selection; native lobby/race acceptance pending Safari',
                'neutralRegistration':True,'nativeRolePCs':['0x49e6e8','0x49e800','0x49ef95'],
                'roleOverrides':['host','client'],'virtualHostAlias':'10.0.0.1'}
        if cache.get('NFS_NET3A_EARLY_QUIT')=='ON':
            assert net3
            result['net3a']={'scope':'HOST original early Quit32 admission; Safari acceptance pending',
                'callsite':'0x4c590c','arguments':[20,32],'role':'HOST','barrierOutcomeSchema':7}
        if cache.get('NFS_NET1_ADDRESS_TRACE_SOURCE'):
            trace=Path(cache['NFS_NET1_ADDRESS_TRACE_SOURCE'])
            evidence=json.loads((trace.parent/'evidence.json').read_text())
            assert fingerprint(trace)==evidence['after'],'Changed NET-1 trace translation'
            result['net1']['addressTrace']=evidence
        if cache.get('NFS_NET1_ADDRESS_PROFILE_DIR'):
            from importlib.util import spec_from_file_location,module_from_spec
            spec=spec_from_file_location('net1_address_profile',ROOT/'scripts/prepare-net1-address-profile.py')
            adapter=module_from_spec(spec);spec.loader.exec_module(adapter)
            result['net1']['addressProfile']=adapter.verify(Path(cache['NFS_NET1_ADDRESS_PROFILE_DIR']))
    for name in artifacts:shutil.copyfile(build/name,destination/name);assert fingerprint(destination/name)==artifacts[name]
    for out in (build/'build-info.json',destination/'build-info.json'):out.write_text(json.dumps(result,indent=2)+'\n')
    if a.storage_probe:
        probe=destination/'storage-tests';probe.mkdir()
        names=('web_storage_test.html','web_storage_test.js','web_storage_test.wasm','web_storage_test.html.symbols')
        for name in names:shutil.copyfile(build/name,probe/name)
        (probe/'build-info.json').write_text(json.dumps({'id':bid,'scope':'Synthetic isolated storage tests; never game saves','artifacts':{name:fingerprint(probe/name) for name in names}},indent=2)+'\n')
    for name,expected in original['artifacts'].items():assert fingerprint(server/name)==expected,name
    print('http://127.0.0.1:8001/'+str(destination.relative_to(server))+'/nfs3hp.html')
if __name__=='__main__':main()
