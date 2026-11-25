"""Shared Safari helpers for the dedicated IPX lobby and grid tests."""
helper = safari_helpers_dir / 'menus.py'
exec(compile(helper.read_text(), str(helper), 'exec'))
identities = {}

def save(name, data):
    with (ROOT / f'{name}.json').open('x') as f:
        json.dump(data, f, indent=2)


def open_ready(side):
    do(['open',side,url])
    state=js("""
      const fs=Module.FS,r=fs.root.mount;
      return {memfs:r.type!==Module.IDBFS&&fs.getMounts(r).every(m=>m.type!==Module.IDBFS&&
          (m===r||m.mountpoint==='/proc/self/fd'))&&!Module.nfsUserStorage,
        isolation:crossOriginIsolated,build:document.querySelector('#build').textContent};
    """)
    end=time.monotonic()+8
    while True:
        page=dataset()
        nodes=[node for row in page['log'] for node in re.findall(rf'\[netipx1\] ready /netipx1/{ipx_path} node=([0-9a-f]{{12}})',row)]
        if nodes or time.monotonic()>=end:break
        time.sleep(.2)
    assert len(nodes)==1 and page['status']=='Ready — temporary session'
    assert page['url']==url and state['memfs'] and state['isolation'] and state['build']==bid
    identities[side]={'node':nodes[0],'context':call('/window'),**state}


_restore_expected = expect
def expect(phrases, timeout=9):
    post_leave = [('games available', 'refresh game list'),
                  ('one player', 'two players', 'connect players'),
                  ('network (ipx)', 'serial')]
    if phrases == post_leave:
        phrases = [*phrases, ('connect players', 'options', 'exit game')]
    return _restore_expected(phrases, timeout)
