#!/usr/bin/env python3
"""Fingerprint a Glide3 build and optionally stage a new opt-in preview."""
import argparse
import json
from pathlib import Path
import re
import shlex
import shutil
import subprocess
from modern_inputs import fingerprint,verify_generation
from modern_glide3 import verify_generation as verify_driver

ROOT=Path(__file__).resolve().parents[1]
def main():
    p=argparse.ArgumentParser(description=__doc__)
    p.add_argument('--storage-probe',action='store_true',help='Stage isolated synthetic IDBFS tests under this new preview')
    p.add_argument('--main-manifest',action='store_true',help='Write the main FullHD + IPX manifest without copying build artifacts')
    p.add_argument('--preview-manifest',action='store_true',help='Write a standalone MEMFS preview manifest without copying build artifacts')
    p.add_argument('--touch-host-release',type=Path,help='Verified dedicated HOST release used by the touch MEMFS preview')
    p.add_argument('--touch-host-build',type=Path,help='Isolated HOST build for the touch lobby experiment')
    p.add_argument('--build',type=Path,required=True);p.add_argument('--served-directory',type=Path)
    a=p.parse_args();build=a.build.resolve();server=a.served_directory.resolve() if a.served_directory else None
    if not build.is_relative_to(ROOT/'build') or (server and not server.is_relative_to(ROOT/'build')):p.error('Ignored build directories only')
    if not (a.main_manifest or a.preview_manifest or server):p.error('--served-directory is required when staging a preview')
    original=json.loads((server/'build-info.json').read_text()) if server else None
    if original:
        for name,expected in original['artifacts'].items():assert fingerprint(server/name)==expected,name
    cache={line.split(':')[0]:line.split('=',1)[1] for line in (build/'CMakeCache.txt').read_text().splitlines() if ':' in line and '=' in line and not line.startswith('//')}
    assert cache['NFS_GLIDE3_GAME_PREVIEW']=='ON'
    persistent=cache.get('NFS_GLIDE3_PERSISTENT_STORAGE')=='ON'
    if a.preview_manifest and (persistent or a.main_manifest or server or a.storage_probe):
        p.error('--preview-manifest requires a standalone temporary MEMFS build')
    touch = cache['NFS_WEB_FLAVOR'] == 'glide3-fullhd-touch' and not persistent
    touch_dedicated = touch and cache.get('NFS_NETIPX18B_NATIVE_LOBBY') == 'ON'
    if bool(a.touch_host_release) != touch_dedicated or (touch_dedicated and not a.preview_manifest):
        p.error('The dedicated touch build requires --preview-manifest and its verified HOST release')
    host_build=a.touch_host_build.resolve() if a.touch_host_build else None
    if host_build and (not touch_dedicated or host_build.parent != ROOT/'build' or
                       not re.fullmatch(r'ipx17b-host-touch-r1[56][a-z0-9-]*',host_build.name)):
        p.error('Expected an isolated R15 or R16 touch HOST build')
    unified_ipx=cache.get('NFS_GLIDE3_IPX')=='ON'
    net1=cache.get('NFS_NET1')=='ON'
    net3=cache.get('NFS_NET3_AUTOMATIC_ROLE')=='ON'
    net4g6b=cache.get('NFS_NET4G6B_RELAY')=='ON'
    if a.main_manifest and (a.storage_probe or not persistent or not unified_ipx or net1
                            or cache['NFS_WEB_FLAVOR']!='glide3-fullhd-ipx-main'
                            or server and (build.is_relative_to(server) or server.is_relative_to(build))):
        p.error('The main manifest requires a separate, persistent FullHD + IPX build')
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
    for name in ('CMakeLists.txt','cmake/Web.cmake','experiments/modern-glide3/game_preview.html','experiments/modern-glide3/frame_capture.js','experiments/modern-glide3/log_download.js','web/fullscreen.js','web/player-controls.js','web/player-controls.css','web/player-critical-record.js','web/touch-controls.js','web/touch-controls.css','web/user-storage.js','web/fog-state.js','experiments/modern-glide3/storage_profile.js','scripts/prepare-glide3-game-preview.py',str(Path(__file__).relative_to(ROOT))):sources[name]=fingerprint(ROOT/name)
    for name in ('web/touch-launcher.js', 'web/menu-mouse.js'):
        sources[name]=fingerprint(ROOT/name)
    if touch:
        name='scripts/prepare-touch-preview.py';sources[name]=fingerprint(ROOT/name)
    if net1:
        for source in (ROOT/'experiments/net1').glob('*'):
            if source.is_file():sources[str(source.relative_to(ROOT))]=fingerprint(source)
    for name in ('experiments/modern-glide3/game_preview.html','experiments/modern-glide3/frame_capture.js','experiments/modern-glide3/log_download.js','experiments/modern-glide3/storage_profile.js'):
        assert (ROOT/name).stat().st_mtime_ns<=(build/'nfs3hp.html').stat().st_mtime_ns,'Launcher source newer than built HTML: '+name
    artifacts={name:fingerprint(build/name) for name in ('nfs3hp.html','nfs3hp.js','nfs3hp.wasm','nfs3hp.data','nfs3hp.html.symbols')}
    result={'id':bid,'scope':'Main Modern Glide3 FullHD + IPX' if a.main_manifest else 'Real NFS startup with experimental Modern Glide3; no gameplay validation',
        'storage':'isolated-IDBFS-glide3' if persistent else 'temporary-MEMFS-only','storageRoot':'/nfs3-glide3-user' if persistent else None,'artifacts':artifacts,'sources':sources,
        'gameIntegration':json.loads((game/'glide3-integration.json').read_text()),'driverManifest':fingerprint(driver/'generation-info.json'),
        'compiledHeaderDependencies':sorted(str(path.relative_to(ROOT)) for path in dependencies if path.suffix=='.h'),
        'configuration':{'variant':'modern','profile':cache['NFS_WEB_FLAVOR'] if a.main_manifest else 'glide3-game-preview','buildType':cache['CMAKE_BUILD_TYPE'],'proxyToPthread':True,'persistentStorageEnabled':persistent,
                         'diagnostics':cache.get('NFS_DIAGNOSTICS','ON') == 'ON'},
        'limits':['16MiB virtual TMU and texture edge256 provisional','Unsupported contracts remain fatal','No Windows visual parity or audible validation']}
    if original:
        result['functionalBuildUnchanged'] = original['id']
    if cache.get('NFS_NET4E12C_DIAGNOSTICS')=='ON':
        from importlib.util import spec_from_file_location,module_from_spec
        spec=spec_from_file_location('net4e12c_profile',ROOT/'scripts/prepare-net4e12c-profile.py')
        module=module_from_spec(spec);spec.loader.exec_module(module)
        result['net4e12c']={'passiveOnly':True,'profile':module.verify(Path(cache['NFS_NET1_ADDRESS_PROFILE_DIR']))}
        for source in (ROOT/'experiments/net4e12c').glob('*.h'):sources[str(source.relative_to(ROOT))]=fingerprint(source)
    if cache.get('NFS_NET4E12E_HOST9_RETIREMENT')=='ON':
        from importlib.util import spec_from_file_location,module_from_spec
        spec=spec_from_file_location('net4e12e_profile',ROOT/'scripts/prepare-net4e12e-profile.py')
        module=module_from_spec(spec);spec.loader.exec_module(module)
        result['net4e12e']={'scope':'HOST9 N3 completed native retirement only','profile':module.verify(Path(cache['NFS_NET1_ADDRESS_PROFILE_DIR']))}
        for source in (ROOT/'experiments/net4e12e').glob('*.h'):sources[str(source.relative_to(ROOT))]=fingerprint(source)
    if cache.get('NFS_NET4E12G_HOST1_RETIREMENT')=='ON':
        from importlib.util import spec_from_file_location,module_from_spec
        spec=spec_from_file_location('net4e12g_profile',ROOT/'scripts/prepare-net4e12g-profile.py')
        module=module_from_spec(spec);spec.loader.exec_module(module)
        result['net4e12g']={'scope':'HOST1 N3 completed native retirement only','profile':module.verify(Path(cache['NFS_NET1_ADDRESS_PROFILE_DIR']))}
        for source in (ROOT/'experiments/net4e12g').glob('*.h'):sources[str(source.relative_to(ROOT))]=fingerprint(source)
    if cache.get('NFS_NET4E12J_DIAGNOSTICS')=='ON':
        from importlib.util import spec_from_file_location,module_from_spec
        spec=spec_from_file_location('net4e12j_profile',ROOT/'scripts/prepare-net4e12j-profile.py')
        module=module_from_spec(spec);spec.loader.exec_module(module)
        result['net4e12j']={'passiveOnly':True,'profile':module.verify(Path(cache['NFS_NET1_ADDRESS_PROFILE_DIR']))}
        for source in (ROOT/'experiments/net4e12j').glob('*.h'):sources[str(source.relative_to(ROOT))]=fingerprint(source)
    if cache.get('NFS_NET4E12L_RUNTIME8_RETIREMENT')=='ON':
        from importlib.util import spec_from_file_location,module_from_spec
        spec=spec_from_file_location('net4e12l_profile',ROOT/'scripts/prepare-net4e12l-profile.py')
        module=module_from_spec(spec);spec.loader.exec_module(module)
        result['net4e12l']={'scope':'HOST Runtime8 N3 one completed native retirement only','profile':module.verify(Path(cache['NFS_NET1_ADDRESS_PROFILE_DIR']))}
        for source in (ROOT/'experiments/net4e12l').glob('*.h'):sources[str(source.relative_to(ROOT))]=fingerprint(source)
    if cache.get('NFS_NET4E12N_HOST_MENU')=='ON':
        from importlib.util import spec_from_file_location,module_from_spec
        spec=spec_from_file_location('net4e12n_profile',ROOT/'scripts/prepare-net4e12n-profile.py')
        module=module_from_spec(spec);spec.loader.exec_module(module)
        result['net4e12n']={'scope':'HOST N3 actions3/11 and2/10 only','profile':module.verify(Path(cache['NFS_NET1_ADDRESS_PROFILE_DIR']))}
        for source in (ROOT/'experiments/net4e12n').glob('*.h'):sources[str(source.relative_to(ROOT))]=fingerprint(source)
    if cache.get('NFS_NET4E12P_PASSIVE')=='ON':
        from importlib.util import spec_from_file_location,module_from_spec
        spec=spec_from_file_location('net4e12p_profile',ROOT/'scripts/prepare-net4e12p-profile.py')
        module=module_from_spec(spec);spec.loader.exec_module(module)
        result['net4e12p']={'passiveOnly':True,'profile':module.verify(Path(cache['NFS_NET1_ADDRESS_PROFILE_DIR']))}
        for source in (ROOT/'experiments/net4e12p').glob('*.h'):sources[str(source.relative_to(ROOT))]=fingerprint(source)
        sources['include/lib/nativewaitaudit.h']=fingerprint(ROOT/'include/lib/nativewaitaudit.h')
    if cache.get('NFS_NET4E12R_FINISH7')=='ON':
        from importlib.util import spec_from_file_location,module_from_spec
        spec=spec_from_file_location('net4e12r_profile',ROOT/'scripts/prepare-net4e12r-profile.py')
        module=module_from_spec(spec);spec.loader.exec_module(module)
        result['net4e12r']={'scope':'Bilateral all-active N3 Finish7 only','profile':module.verify(Path(cache['NFS_NET1_ADDRESS_PROFILE_DIR']))}
        for source in (ROOT/'experiments/net4e12r').glob('*.h'):sources[str(source.relative_to(ROOT))]=fingerprint(source)
    if cache.get('NFS_NET4S2_HOST_MENU')=='ON':
        from importlib.util import spec_from_file_location,module_from_spec
        spec=spec_from_file_location('net4s2_profile',ROOT/'scripts/prepare-net4s2-profile.py')
        module=module_from_spec(spec);spec.loader.exec_module(module)
        result['net4s2']={'scope':'All-active HOST N3 Summary33 / action4 EarlyQuit32 only','profile':module.verify(Path(cache['NFS_NET1_ADDRESS_PROFILE_DIR']))}
        for source in (ROOT/'experiments/net4s2').glob('*.h'):sources[str(source.relative_to(ROOT))]=fingerprint(source)
    if net4g6b:
        assert net1 and net3 and not persistent and not a.storage_probe
        witness=result['net4s2']['profile'].get('net4g6d5')
        if witness:
            assert bid.startswith('nfs3-net4g6d5-pause-lock-witness-')
            for name,expected in witness['sources'].items():
                source=ROOT/'experiments/net4g6d5'/name
                assert fingerprint(source)==expected,name
                sources[str(source.relative_to(ROOT))]=expected
            assert b'nfs_net4g6d5_snapshot' in (build/'nfs3hp.js').read_bytes()
            result['net4g6d5']=witness
        else:
            assert bid.startswith('nfs3-net4g6b-dynamic-relay-preview-')
        relay='ws://127.0.0.1:8014/net1'
        assert relay.encode() in (build/'nfs3hp.wasm').read_bytes(), 'Experimental relay missing from WASM'
        sources['experiments/net4g6a/relay.cjs']=fingerprint(ROOT/'experiments/net4g6a/relay.cjs')
        result['net4g6b']={'relay':relay,'maxEndpoints':8,'cardinality':'native Client-Server',
            'temporaryMEMFS':True,'roles':'automatic native Create/Join','safariAcceptance':'pending'}
        for section,scope in (('net4e12n','net4e12nScope'),('net4e12r','net4e12rScope'),('net4s2','net4s2Scope')):
            result[section]['scope']=result[section]['profile'][scope]
    if unified_ipx or cache.get('NFS_NETIPX1')=='ON':
        assert not net1 and (unified_ipx or not persistent)
        ipx_url = 'ws://127.0.0.1:8015/netipx1/preview'
        if unified_ipx or cache.get('NFS_NETIPX2') == 'ON':
            ipx_url = 'ws://127.0.0.1:8016/netipx1/ipx2'
            path = 'scripts/prepare-net-ipx2-profile.py'
            sources[path] = fingerprint(ROOT/path)
        result['netIpx1']={'url':ipx_url,'capacity':4,'nativeProvider':'IPX'}
        if unified_ipx:
            menu=build/'generated/ipx-connect.mnu'
            packed_offsets=re.findall(
                r'"filename":\s*"/game/fedata/menus/connect\.mnu",\s*"start":\s*(\d+),\s*"end":\s*(\d+)',
                (build/'nfs3hp.js').read_text())
            assert len(packed_offsets)==1, 'Expected one active Connect Players menu in the package'
            start,end=map(int,packed_offsets[0])
            with (build/'nfs3hp.data').open('rb') as package:
                package.seek(start)
                assert package.read(end-start)==menu.read_bytes(), 'Packaged IPX menu mismatch'
            result['netIpx1'].update(defaultProvider='IPX', tcpInMenu=False, providerMenu=fingerprint(menu))
            if touch:
                result['netIpx1'].update(url='/netipx1/ipx2', sameOrigin=True)
            sources['scripts/prepare-glide3-ipx-menu.py']=fingerprint(ROOT/'scripts/prepare-glide3-ipx-menu.py')
        for name in ('guest.cpp','guest.h','relay.cjs','browser.js'):
            path=ROOT/'experiments/netipx1'/name
            sources[str(path.relative_to(ROOT))]=fingerprint(path)
        sources['experiments/net1/relay.cjs']=fingerprint(ROOT/'experiments/net1/relay.cjs')
    if a.main_manifest and cache.get('NFS_GLIDE3_DEDICATED_VOICE') == 'ON':
        assert all(cache.get(option) == 'ON' for option in (
            'NFS_GLIDE3_TOUCH_UI', 'NFS_NETIPX17B', 'NFS_NETIPX18A_GRID',
            'NFS_NETIPX18B_NATIVE_LOBBY', 'NFS_NETIPX17D_TRAFFIC_STORAGE'))
        assert cache.get('NFS_GLIDE3_DEDICATED_ENTRY') != 'ON'
        result.update(deployment='dedicated', unified=True, touchLobbyR15=True, touchLobbyR16=True,
                      diagnostics=result['configuration']['diagnostics'])
        result['netIpx1'].update(
            url='/netipx1/ipx17b', sameOrigin=True, capacity=17, dedicatedProfile='ipx17b',
            dedicatedLobby=True, lobbyTraffic=True, roomRestart=True, nativeRoomJoin=True,
            roomDirectory=True, directCreate=True, trafficStorage='hometown-pursuit-rush-capacity76',
            vehicleCapacity=76, trafficProfile='off', trafficPool=0)
        if cache.get('NFS_CONVERSION_ROOM') == 'ON':
            result['netIpx1']['conversion'] = True
        result['pursuitPopulation'] = {'allInterceptorAiRunners': 8, 'compactFromRacers': 9,
                                       'rushHourTraffic': 40}
        result['lobbyVoice'] = {'scope': 'lobby-and-race', 'modes': ['Full', 'Team', 'Proximity'],
                                'proximity': True, 'livekit': '1.13.11', 'browserSdk': '2.25.0',
                                'returnToLobby': True}
        source = 'experiments/netipx1/voice/voice.js'
        sources[source] = fingerprint(ROOT/source)
        for name in ('livekit-client.umd.js', 'voice.js'):
            artifacts[name] = fingerprint(build/name)
        assert artifacts['voice.js'] == sources[source]
        assert artifacts['livekit-client.umd.js']['sha256'] == (
            ROOT/'experiments/netipx1/voice/browser-sdk.sha256').read_text().strip()
    if touch:
        result.update(revision=subprocess.check_output(['git','rev-parse','HEAD'],cwd=ROOT,text=True).strip(),
                      sourceModified=bool(subprocess.check_output(['git','status','--porcelain'],cwd=ROOT)))
        result['configuration']['profile']=cache['NFS_WEB_FLAVOR']
    if touch_dedicated:
        host_root=a.touch_host_release.resolve()
        release=json.loads((host_root/'release.json').read_text())
        reference=json.loads((host_root/'build/ipx17b-client-release/build-info.json').read_text())
        assert reference['revision']==release['revision'] and reference['storage']=='temporary-MEMFS-only'
        assert reference['artifacts']['nfs3hp.data']==artifacts['nfs3hp.data']
        assert all(cache.get(flag)=='ON' for flag in ('NFS_NETIPX17B','NFS_NETIPX18A_GRID','NFS_NETIPX17D_TRAFFIC_STORAGE'))
        host_artifacts={}
        for name in ('simhts_probe.js','simhts_probe.wasm'):
            path=f'build/ipx17b-host-release/{name}'
            record=fingerprint(host_root/path)
            assert record['sha256']==release['files'][path],path
            host_artifacts[name]=record
        result['dedicatedHost']={'revision':release['revision'],'artifacts':host_artifacts,
                                'releaseManifest':fingerprint(host_root/'release.json')}
        if host_build:
            result['dedicatedHost'].update(build=host_build.name, sourceBase=result['revision'], artifacts={
                name:fingerprint(host_build/name) for name in host_artifacts})
            result['touchLobbyR15']=True
            if host_build.name.startswith('ipx17b-host-touch-r16'):
                result['touchLobbyR16']=True
        result['netIpx1'].update(reference['netIpx1'],url='/netipx1/ipx17b',sameOrigin=True,
                                playerCreatesRoom=True,namedRooms=True,creatorControl=True)
        result['pursuitPopulation']=reference['pursuitPopulation']
        if cache.get('NFS_GLIDE3_DEDICATED_VOICE') == 'ON':
            sdk='build/ipx17b-client-release/livekit-client.umd.js'
            source='experiments/netipx1/voice/voice.js'
            assert fingerprint(host_root/sdk)['sha256']==release['files'][sdk]
            shutil.copyfile(host_root/sdk,build/'livekit-client.umd.js')
            shutil.copyfile(ROOT/source,build/'voice.js')
            sources[source]=fingerprint(ROOT/source)
            for name in ('livekit-client.umd.js','voice.js'):
                artifacts[name]=fingerprint(build/name)
            result['touchVoice']={'signalPath':'/touch-voice','scope':'isolated LiveKit for this preview'}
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
        if cache.get('NFS_NET4B_THREE_LOBBY')=='ON':
            assert net3 and not persistent
            result['net1']['relay']='ws://127.0.0.1:8004/net1'
            result['net4b']={'scope':'Three-endpoint native lobby; Safari acceptance pending; no three-machine race admission',
                'maxEndpoints':3,'temporaryMEMFS':True,'raceAdmissionUnchanged':True}
        if cache.get('NFS_NET4D3_READINESS')=='ON':
            assert net3 and not persistent and cache.get('NFS_NET4B_THREE_LOBBY')=='ON'
            from importlib.util import spec_from_file_location,module_from_spec
            spec=spec_from_file_location('net4d3_profile',ROOT/'scripts/prepare-net4d3-profile.py')
            module=module_from_spec(spec);spec.loader.exec_module(module)
            result['net4d3']={'scope':'Experimental readiness only; three-Safari acceptance pending','callsites':['0x49acb1','0x49acc0'],'hostArguments':[[60,1],[30,1]],'clientArguments':[[30,1]],'mainEntry':'0x4f7fa0','laterNAdmission':False,'profile':module.verify(Path(cache['NFS_NET1_ADDRESS_PROFILE_DIR']))}
            result['net4b']['raceAdmissionUnchanged']=False
            for source in (ROOT/'experiments/net4d3').glob('*.h'):sources[str(source.relative_to(ROOT))]=fingerprint(source)
        if cache.get('NFS_NET4D4B_LOADING')=='ON':
            assert cache.get('NFS_NET4D3_READINESS')=='ON' and not persistent
            spec=spec_from_file_location('net4d4b_profile',ROOT/'scripts/prepare-net4d4b-profile.py')
            module=module_from_spec(spec);spec.loader.exec_module(module)
            result['net4d4b']={'scope':'Loading15/16 only; Safari acceptance pending','phases':[15,16],'callsites':['0x49bb07','0x49bb83'],'laterNAdmission':False,'profile':module.verify(Path(cache['NFS_NET1_ADDRESS_PROFILE_DIR']))}
            for source in (ROOT/'experiments/net4d4b').glob('*.h'):sources[str(source.relative_to(ROOT))]=fingerprint(source)
        if cache.get('NFS_NET4D5B_LOADING')=='ON':
            assert cache.get('NFS_NET4D4B_LOADING')=='ON' and not persistent
            spec=spec_from_file_location('net4d5b_profile',ROOT/'scripts/prepare-net4d5b-profile.py')
            module=module_from_spec(spec);spec.loader.exec_module(module)
            result['net4d5b']={'scope':'Ten authenticated Loading sites; Safari acceptance pending','temporaryMEMFS':True,'profile':module.verify(Path(cache['NFS_NET1_ADDRESS_PROFILE_DIR']))}
            result['net4d4b']['laterNAdmission']=True
            for source in (ROOT/'experiments/net4d5b').glob('*.h'):sources[str(source.relative_to(ROOT))]=fingerprint(source)
        if cache.get('NFS_NET4E2B_RUNTIME8')=='ON':
            assert cache.get('NFS_NET4D5B_LOADING')=='ON' and not persistent
            spec=spec_from_file_location('net4e2b_profile',ROOT/'scripts/prepare-net4e2b-profile.py')
            module=module_from_spec(spec);spec.loader.exec_module(module)
            result['net4e2b']={'scope':'Runtime8 N>2 only; Continue observation only; Safari acceptance pending','temporaryMEMFS':True,'profile':module.verify(Path(cache['NFS_NET1_ADDRESS_PROFILE_DIR']))}
            for source in (ROOT/'experiments/net4e2b').glob('*.h'):sources[str(source.relative_to(ROOT))]=fingerprint(source)

        if cache.get('NFS_NET4E4_HOST9')=='ON':
            assert cache.get('NFS_NET4E2B_RUNTIME8')=='ON' and not persistent
            spec=spec_from_file_location('net4e4_profile',ROOT/'scripts/prepare-net4e4-profile.py')
            module=module_from_spec(spec);spec.loader.exec_module(module)
            result['net4e4']={'scope':'HOST9 N>2 only; phase1 observation only; Continue pending Safari','temporaryMEMFS':True,'profile':module.verify(Path(cache['NFS_NET1_ADDRESS_PROFILE_DIR']))}
            for source in (ROOT/'experiments/net4e4').glob('*.h'):sources[str(source.relative_to(ROOT))]=fingerprint(source)

        if cache.get('NFS_NET4E8_HOST1')=='ON':
            from importlib.util import spec_from_file_location,module_from_spec
            spec=spec_from_file_location('net4e8_profile',ROOT/'scripts/prepare-net4e8-profile.py')
            module=module_from_spec(spec);spec.loader.exec_module(module)
            result['net4e8']={'scope':'HOST1 N>2 only; original HOST9/reset required; Continue pending Safari','temporaryMEMFS':True,'profile':module.verify(Path(cache['NFS_NET1_ADDRESS_PROFILE_DIR']))}
            for source in (ROOT/'experiments/net4e8').glob('*.h'):sources[str(source.relative_to(ROOT))]=fingerprint(source)
        if cache.get('NFS_NET4E6_CLIENT1')=='ON':
            assert cache.get('NFS_NET4E4_HOST9')=='ON' and not persistent
            spec=spec_from_file_location('net4e6_profile',ROOT/'scripts/prepare-net4e6-profile.py')
            module=module_from_spec(spec);spec.loader.exec_module(module)
            result['net4e6']={'scope':'CLIENT1 N>2 only; HOST1 unchanged; Continue pending Safari','temporaryMEMFS':True,'profile':module.verify(Path(cache['NFS_NET1_ADDRESS_PROFILE_DIR']))}
            for source in (ROOT/'experiments/net4e6').glob('*.h'):sources[str(source.relative_to(ROOT))]=fingerprint(source)

        if cache.get('NFS_NET4E13B_HOST11')=='ON':
            assert cache.get('NFS_NET4E8_HOST1')=='ON' and not persistent
            spec=spec_from_file_location('net4e13b_profile',ROOT/'scripts/prepare-net4e13b-profile.py')
            module=module_from_spec(spec);spec.loader.exec_module(module)
            result['net4e13b']={'scope':'HOST action3 N2 call4c594c(20,11) only; Safari pending','temporaryMEMFS':True,'profile':module.verify(Path(cache['NFS_NET1_ADDRESS_PROFILE_DIR']))}
            for source in (ROOT/'experiments/net4e13b').glob('*.h'):sources[str(source.relative_to(ROOT))]=fingerprint(source)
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
        if net4g6b:
            result['net1'].update(relay=relay,scope='Experimental native Client-Server transport')
            result['net4b'].update(maxEndpoints=8,scope='Native lobby and automatic role baseline')
    manifest = json.dumps(result,indent=2)+'\n'
    if a.main_manifest or a.preview_manifest:
        out=build/'build-info.json.tmp'
        out.write_text(manifest)
        out.replace(build/'build-info.json')
        print(f'{bid}: build manifest written to {build}')
        return
    destination=server/'glide3-game-preview'/bid;destination.mkdir(parents=True,exist_ok=False)
    for name in artifacts:shutil.copyfile(build/name,destination/name);assert fingerprint(destination/name)==artifacts[name]
    for out in (build/'build-info.json',destination/'build-info.json'):out.write_text(manifest)
    if a.storage_probe:
        probe=destination/'storage-tests';probe.mkdir()
        names=('web_storage_test.html','web_storage_test.js','web_storage_test.wasm','web_storage_test.html.symbols')
        for name in names:shutil.copyfile(build/name,probe/name)
        (probe/'build-info.json').write_text(json.dumps({'id':bid,'scope':'Synthetic isolated storage tests; never game saves','artifacts':{name:fingerprint(probe/name) for name in names}},indent=2)+'\n')
    for name,expected in original['artifacts'].items():assert fingerprint(server/name)==expected,name
    print('http://127.0.0.1:8001/'+str(destination.relative_to(server))+'/nfs3hp.html')
if __name__=='__main__':main()
