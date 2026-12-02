"""Verify the 16B-derived MEMFS Safari client for the separate 17A relay."""

from hashlib import file_digest
import json
import os
from pathlib import Path
import sys


def main():
    checkout = Path(__file__).resolve().parents[1]
    name = sys.argv[1] if len(sys.argv) == 2 else 'ipx17a-client'
    expanded = name.startswith('ipx17b-client-')
    reference_path = (checkout / 'build/ipx17a-client-room-v42/build-info.json' if expanded else
                      checkout.parents[1] / 'net-ipx-16b/checkout/build/ipx16b/build-info.json')
    main_build = os.environ.get('NET_IPX_CLIENT_MAIN_MANIFEST')
    if main_build:
        main = json.loads(Path(main_build).read_text())
        assert main['configuration']['profile'] == 'glide3-fullhd-ipx-main'
        reference = {'storage': 'temporary-MEMFS-only', 'storageRoot': None,
                     'artifacts': main['artifacts'],
                     'netIpx1': {'defaultProvider': 'IPX', 'nativeProvider': 'IPX',
                                 'tcpInMenu': False, 'ninePlayerProfile': True}}
    else:
        reference = json.loads(Path(os.environ.get("NET_IPX_CLIENT_REFERENCE", reference_path)).read_text())
    build = checkout / 'build' / name
    cache = (build / 'CMakeCache.txt').read_text()
    persistent = 'NFS_GLIDE3_PERSISTENT_STORAGE:BOOL=ON' in cache
    touch = 'NFS_GLIDE3_TOUCH_UI:BOOL=ON' in cache
    assert 'NFS_NETIPX16B:BOOL=ON' in cache and (not persistent or touch and expanded)
    if name != 'ipx17a-client':
        assert 'NFS_NETIPX17A:BOOL=ON' in cache
    wide = 'NFS_NETIPX17A_WIDE_START:BOOL=ON' in cache
    bid = (build / 'web-build-id.txt').read_text().strip()
    assert bid.startswith('nfs3-glide3-fullhd-ipx-17b-' if expanded else 'nfs3-glide3-fullhd-ipx-17a-client-')
    if expanded:
        assert 'NFS_NETIPX17B:BOOL=ON' in cache
    voice = 'NFS_GLIDE3_DEDICATED_VOICE:BOOL=ON' in cache
    artifacts = {}
    names = list(reference['artifacts'])
    if voice:
        names.extend(['voice.js', 'livekit-client.umd.js'])
    for name in names:
        with (build / name).open('rb') as data:
            artifacts[name] = {'size': (build / name).stat().st_size, 'sha256': file_digest(data, 'sha256').hexdigest()}
    assert artifacts['nfs3hp.data'] == reference['artifacts']['nfs3hp.data']
    route = '8064/netipx1/ipx17a' if wide else '8063/netipx1/ipx9'
    net_ipx = {**reference['netIpx1'], 'url': f'ws://127.0.0.1:{route}', 'capacity': 10 if wide else 9}
    if wide:
        net_ipx['dedicatedLobby'] = True
    packaged = expanded and os.environ.get('NET_IPX_RELEASE_BUILD') == '1'
    if expanded:
        port = os.environ.get("NET_IPX_DEDICATED_PORT", "8067")
        assert (port.isascii() and port.isdecimal() and 1024 <= int(port) <= 65535
                if packaged else port in ('8067', '8068', '8069', '8074', '8075', '8076', '8077'))
        net_ipx.update(url=f'ws://127.0.0.1:{port}/netipx1/ipx17b', capacity=17, dedicatedProfile='ipx17b')
    pursuit_capacity = 'NFS_NETIPX17D_TRAFFIC_STORAGE:BOOL=ON' in cache
    if pursuit_capacity:
        assert expanded and wide and (packaged or port in ('8074', '8075', '8076', '8077'))
        net_ipx.update(trafficStorage='hometown-pursuit-rush-capacity76', vehicleCapacity=76,
                       trafficProfile='off', trafficPool=0)
    if expanded and (packaged or port in ('8074', '8075', '8076', '8077')):
        assert pursuit_capacity and 'NFS_NETIPX18B_NATIVE_LOBBY:BOOL=ON' in cache
        net_ipx['lobbyTraffic'] = True
        if packaged or port in ('8074', '8076', '8077'):
            net_ipx['roomRestart'] = True
        if packaged or port in ('8074', '8077'):
            net_ipx['nativeRoomJoin'] = True
        if packaged or port == '8074':
            net_ipx.update(roomDirectory=True, directCreate=True)
    manifest = {**reference, 'id': bid, 'scope': '17B loopback dedicated experiment' if expanded else '17A loopback CPU-host experiment, Safari client',
                'netIpx1': net_ipx, 'artifacts': artifacts}
    if packaged:
        manifest['deployment'] = 'dedicated'
        manifest['diagnostics'] = 'NFS_DIAGNOSTICS:BOOL=OFF' not in cache
    if persistent:
        manifest.update(storage='isolated-IDBFS-glide3', storageRoot='/nfs3-glide3-user')
    if touch:
        manifest.update(touchLobbyR15=True, touchLobbyR16=True)
    if pursuit_capacity:
        manifest['pursuitPopulation'] = {'allInterceptorAiRunners': 8, 'compactFromRacers': 9,
                                         'rushHourTraffic': 40}
    if voice:
        manifest['lobbyVoice'] = {'scope': 'lobby-and-race', 'modes': ['Full', 'Team', 'Proximity'],
                                  'proximity': True, 'livekit': '1.13.11', 'browserSdk': '2.25.0',
                                  'returnToLobby': True}
    with (build / 'build-info.json').open('x') as output:
        json.dump(manifest, output, indent=2)
    print(bid)


if __name__ == '__main__':
    main()
