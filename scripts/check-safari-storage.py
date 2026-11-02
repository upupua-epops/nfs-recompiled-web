#!/usr/bin/env python3
"""Exercise synthetic user files in isolated IDBFS namespaces, only in Safari."""
import argparse
import json
import tempfile
import time
import uuid
from pathlib import Path
from urllib.request import Request, urlopen
from urllib.error import HTTPError


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('--directory', type=Path, default=Path('build/web-modern-storage'))
    parser.add_argument('--session', help='Reuse an owned Safari session; keep it open and preserve its game database')
    parser.add_argument('--url-prefix',default='',help='Separate staged test path on fixed port 8001')
    parser.add_argument('--extended',action='store_true',help='Uncertain saves, real transaction aborts and Web Lock lifecycle')
    args = parser.parse_args()
    import re
    if args.url_prefix and not re.fullmatch(r'[a-zA-Z0-9/-]+',args.url_prefix):parser.error('Unsafe test URL prefix')
    project = Path(__file__).resolve().parents[1]
    output = Path(tempfile.mkdtemp(prefix='storage-test-', dir=project/'local'))
    prefix = '/nfs3-storage-test-'+uuid.uuid4().hex
    roots = [prefix+'-'+str(n) for n in range(4)]
    evidence = []

    def request(path, body=None, method=None):
        req = Request('http://127.0.0.1:4444'+path,
                      data=json.dumps(body).encode() if body is not None else None,
                      headers={'Content-Type':'application/json'},
                      method=method or ('POST' if body is not None else 'GET'))
        try:
            with urlopen(req, timeout=40) as response:
                value = json.load(response)['value']
        except HTTPError as error:
            raise RuntimeError(error.read().decode()) from error
        if isinstance(value, dict) and value.get('error'):
            raise RuntimeError(value)
        return value

    session = args.session or request('/session', {'capabilities':{'alwaysMatch':{'browserName':'safari'}}})['sessionId']
    base = '/session/'+session

    def js(script):
        return request(base+'/execute/sync', {'script':script,'args':[]})

    def run(script):
        value = request(base+'/execute/async', {'script':
            'const done=arguments[arguments.length-1];(async()=>{'+script+
            '})().then(value=>done({ok:true,value})).catch(e=>done({ok:false,error:String(e),stack:e.stack}));', 'args':[]})
        if not value['ok']:
            raise RuntimeError(value)
        return value.get('value')

    def navigate(root):
        request(base+'/url', {'url':'http://127.0.0.1:8001/'+(args.url_prefix.strip('/')+'/' if args.url_prefix else '')+'web_storage_test.html?root='+root})
        for _ in range(150):
            state = js('return {ready:!!window.storageReady,error:window.storageFailure};')
            if state['ready'] or state.get('error'):
                break
            time.sleep(.2)  # Readiness watchdog, never an interleaving mechanism.
        assert state['ready'] and not state.get('error'), state
        assert json.loads((args.directory/'build-info.json').read_text())['id'] in js("return document.querySelector('#build').textContent")

    def save(label, result=None):
        report = js("return {build:document.querySelector('#build').textContent,status:document.querySelector('#status').textContent,storage:Module.nfsUserStorage.info(),log:document.querySelector('#log').textContent};")
        report.update(label=label, result=result)
        evidence.append(report)
        (output/(label+'.json')).write_text(json.dumps(report, indent=2)+'\n')
        print(label, result or report['storage'], flush=True)

    helpers = """
      const FS=Module.FS,S=Module.nfsUserStorage;
      const assert=(ok,text)=>{if(!ok)throw Error(text);};
      const path='/game/fedata/config/config.dat';
      const config=()=>{const b=new Uint8Array(0x20f0);b[0]=0xf0;b[1]=0x20;b[32]=77;return b;};
      const db=()=>new Promise((res,rej)=>Module.IDBFS.getDB(S.info().root,(e,d)=>e?rej(e):res(d)));
      const entry=async name=>{const d=await db();return new Promise((res,rej)=>{const t=d.transaction(['FILE_DATA'],'readonly'),r=t.objectStore('FILE_DATA').get(name);t.oncomplete=()=>res(r.result);t.onerror=t.onabort=()=>rej(t.error);});};
      const put=async(name,value)=>{const d=await db();await new Promise((res,rej)=>{const t=d.transaction(['FILE_DATA'],'readwrite');t.objectStore('FILE_DATA').put(value,name);t.oncomplete=res;t.onerror=t.onabort=()=>rej(t.error);});};
    """
    try:
        request(base+'/window/rect', {'width':1100,'height':900})
        navigate(roots[0])
        assert js("return Module.nfsUserStorage.info().state") == 'ready'
        assert not js("return Module.FS.analyzePath('/game/fedata/config/config.dat').exists")
        run("Module.nfsUserStorage.fileClosed('/game/fedata/stats/records.dat');if(Module.nfsUserStorage.info().revision!==0)throw Error('Untouched baseline queued for persistence');")
        save('first-run')
        run("Module.callMain([]);await new Promise((res,rej)=>{const end=Date.now()+10000;function poll(){if(Module.workerFinished)res();else if(Date.now()>end)rej(Error('worker timeout'));else setTimeout(poll,10);}poll();});await Module.nfsUserStorage.flush();return Module.nfsUserStorage.info();")
        assert js('return Module.nfsUserStorage.info().savedRevision') == 2
        save('worker-save')
        navigate(roots[0])  # A new page/runtime, same isolated database.
        run("Module.callMain(['restore']);await new Promise((res,rej)=>{const end=Date.now()+10000;function poll(){if(Module.workerFinished)res();else if(Date.now()>end)rej(Error('worker restore timeout'));else setTimeout(poll,10);}poll();});")
        assert 'STORAGE-WORKER-RESTORE-PASS' in js("return document.querySelector('#log').textContent")
        save('reload-restored')
        # Same schema and real IndexedDB transaction, explicit synthetic root.
        # Never opens /nfs3-user or /nfs3-glide3-user.
        for level in ('off','original','medium','high','extreme'):
            result=run(helpers+"""
              const bytes=FS.readFile(path).slice();
              assert(S.setFogLevel(LEVEL),'preference rejected');
              assert(await S.flush(),'preference transaction failed');
              assert(S.info().committedFogLevel===LEVEL && !S.info().preferencePending,'premature/incorrect confirmation');
              assert(FS.readFile(path).every((v,i)=>v===bytes[i]),'native payload changed');
              return S.info().committedFogLevel;
            """.replace('LEVEL',json.dumps(level)))
            navigate(roots[0])
            assert js('return Module.nfsUserStorage.info().fogLevel')==level
            save('fog-roundtrip-'+level,result)
        # Seed only a historical preference in this explicit synthetic database.
        retired = run(helpers+"""
          const name=S.info().root+'/manifest.json',record=await entry(name);
          const manifest=JSON.parse(new TextDecoder().decode(record.contents));
          manifest.preferences.fogLevel='castillayleon';
          record.contents=new TextEncoder().encode(JSON.stringify(manifest));
          record.timestamp=new Date(record.timestamp.getTime()+1);await put(name,record);
          return manifest;
        """)
        navigate(roots[0])
        result=run(helpers+"""
          const old=OLD,record=await entry(S.info().root+'/manifest.json');
          const current=JSON.parse(new TextDecoder().decode(record.contents));
          old.preferences.fogLevel='original';
          // WebDriver transports objects as dictionaries and can reorder keys;
          // compare all values and array order, not JSON property insertion order.
          const canonical=v=>Array.isArray(v)?v.map(canonical):v && typeof v==='object'?
            Object.fromEntries(Object.keys(v).sort().map(k=>[k,canonical(v[k])])):v;
          assert(JSON.stringify(canonical(current))===JSON.stringify(canonical(old)),
            'migration changed other manifest fields: '+JSON.stringify({current,expected:old}));
          for(const file of current.files)if(!file.deleted){
            const stored=(await entry(S.info().root+'/files/'+file.path)).contents;
            const hash=Array.from(new Uint8Array(await crypto.subtle.digest('SHA-256',stored))).map(x=>x.toString(16).padStart(2,'0')).join('');
            assert(hash===file.sha256,'migration changed native payload');
          }
          assert(S.info().fogLevel==='original' && S.info().committedFogLevel==='original' && !S.info().preferencePending,'migration unconfirmed');
          assert(!S.setFogLevel('castillayleon'),'retired preference selectable');
          return {result:'PASS: real IndexedDB retirement changes only preference; native bytes/hashes retained',
            serializationOrderChanged:JSON.stringify(current)!==JSON.stringify(old)};
        """.replace('OLD',json.dumps(retired)))
        save('retired-fog-migrated',result)
        navigate(roots[0])  # Reset per-page revisions for the following cases.

        result = run(helpers+"""
          const original=FS.syncfs.bind(FS);let resume,enteredResolve,held=false;
          const entered=new Promise(res=>enteredResolve=res);
          FS.syncfs=(populate,cb)=>{if(!populate&&!held){held=true;resume=()=>original(false,cb);enteredResolve();}else original(populate,cb);};
          try {
            S.configSaveRequested('synthetic-menu-confirm');
            assert(S.info().configRequested && S.info().savedRevision===0,'menu confirmation reported a completed save');
            let b=FS.readFile(path).slice();b[32]=95;FS.writeFile(path,b);S.fileClosed(path);S.configSaveFinished();
            assert(!S.info().configRequested,'valid game close did not acknowledge the writer');
            const writing=S.flush();await entered;
            assert(S.info().savedRevision===0,'premature saved acknowledgement');
            b=b.slice();b[32]=96;FS.writeFile(path,b);S.fileClosed(path);resume();
            assert(await writing,'flush failed');
            assert(S.info().revision===2 && S.info().savedRevision===2 && !S.info().pending,'lost consecutive write');
            assert((await entry(S.info().root+'/files/fedata/config/config.dat')).contents[32]===96,'stale snapshot');
            assert(FS.readFile('/game/immutable.bin',{encoding:'utf8'})==='unchanged fixture resource','resource changed');
            return 'PASS: explicit sync gate, two commits, latest bytes retained, resource intact';
          } finally {FS.syncfs=original;}
        """)
        save('consecutive-writes',result)
        result=run(helpers+"""
          const original=FS.syncfs.bind(FS);let resume,enteredResolve,held=false;
          const entered=new Promise(res=>enteredResolve=res);
          FS.syncfs=(populate,cb)=>{if(!populate&&!held){held=true;resume=()=>original(false,cb);enteredResolve();}else original(populate,cb);};
          try {
            const b=FS.readFile(path).slice();b[32]=97;FS.writeFile(path,b);S.fileClosed(path);
            const writing=S.flush();await entered;S.fileError(path);resume();
            assert(!await writing && S.info().state==='save-error','earlier commit hid later game-file failure');
            S.fileClosed(path);assert(await S.retry(),'valid later close did not recover');
            return 'PASS: a completed older commit cannot hide a newer file error';
          } finally {FS.syncfs=original;}
        """)
        save('file-error-during-sync',result)
        result=run(helpers+"""
          S.fileError(path);
          const other='/game/fedata/save/test.kot';FS.writeFile(other,FS.readFile(path));S.fileClosed(other);
          assert(!await S.retry() && S.info().state==='save-error','a different saved file hid the failed config write');
          S.fileClosed(path);assert(await S.retry(),'matching successful close did not recover');
          assert(!S.info().failedFiles.length,'failed path remained after recovery');
          return 'PASS: another file cannot clear an unpublished game-file error';
        """)
        save('separate-file-failure',result)
        result=run(helpers+"""
          const revision=S.info().savedRevision, before=(await entry(S.info().root+'/files/fedata/config/config.dat')).contents.slice();
          S.configSaveRequested('synthetic-declined-writer');
          await S.requestPersistence();
          assert(S.info().configRequested && !S.info().detail.startsWith('Saved locally:'),'pending confirmation masked by durability grant');
          S.configSaveFinished();
          assert(S.info().state==='save-error' && S.info().savedRevision===revision,'declined writer reported success');
          const after=(await entry(S.info().root+'/files/fedata/config/config.dat')).contents;
          assert(before.length===after.length && before.every((v,i)=>after[i]===v),'declined writer overwrote saved data');
          S.fileClosed(path);assert(await S.retry(),'valid matching close did not recover');
          return 'PASS: declined game writer stays unsaved, existing bytes preserved, durability button cannot confirm pending data';
        """)
        save('declined-config-writer',result)
        # Incompatible schema: do not restore or overwrite; temporary mode is explicit.
        run(helpers+"""
          const name=S.info().root+'/manifest.json',e=await entry(name),m=JSON.parse(new TextDecoder().decode(e.contents));
          m.schema=999;e.contents=new TextEncoder().encode(JSON.stringify(m));await put(name,e);
        """)
        navigate(roots[0])
        result=run(helpers+"""
          assert(S.info().state==='blocked'&&!S.canStart(),'incompatible data allowed start');
          const before=(await entry(S.info().root+'/manifest.json')).contents.slice();
          assert(S.temporary(),'explicit temporary choice failed');FS.writeFile(path,config());S.fileClosed(path);assert(!await S.flush(),'temporary persisted');
          const after=(await entry(S.info().root+'/manifest.json')).contents;
          assert(before.every((v,i)=>after[i]===v),'incompatible data overwritten');
          return 'PASS: incompatible schema blocks restore, explicit temporary mode preserves DB';
        """)
        save('incompatible-schema',result)
        navigate(roots[1])
        result=run(helpers+"""
          const original=FS.syncfs.bind(FS);
          FS.syncfs=(populate,cb)=>populate?original(true,cb):cb(new DOMException('Injected quota failure','QuotaExceededError'));
          FS.writeFile(path,config());S.fileClosed(path);
          assert(!await S.flush(),'quota failure reported success');assert(S.info().state==='save-error'&&S.info().savedRevision===0&&S.info().pending===1,'quota state lost');
          assert(!await entry(S.info().root+'/manifest.json'),'failed transaction created save');
          FS.syncfs=original;
          const persist=navigator.storage.persist;navigator.storage.persist=async()=>false;
          try {assert(await S.requestPersistence()===false,'grant fiction');assert(await S.retry(),'retry failed');}
          finally {navigator.storage.persist=persist;}
          assert(S.info().savedRevision===1,'normal save depends on persistent grant');
          const name=S.info().root+'/files/fedata/config/config.dat',e=await entry(name);e.contents[32]^=1;await put(name,e);
          return 'PASS: quota failure retains pending bytes; explicit retry saves with persist=false';
        """)
        save('quota-and-denied-grant',result)
        navigate(roots[1])
        assert js("return Module.nfsUserStorage.info().state") == 'blocked'
        save('invalid-checksum','PASS: corrupt payload blocked before game restoration')
        navigate(roots[2])
        result=run(helpers+"""
          await S.dispose();FS.unmount(S.info().root);
          const original=Module.IDBFS.getDB;Module.IDBFS.getDB=(name,cb)=>cb(new DOMException('Injected access failure','SecurityError'));
          const other=createNfsUserStorage(Module,{root:S.info().root+'-access'});
          try {assert(!await other.initialize()&&other.info().state==='blocked'&&!other.canStart(),'restore error treated as empty');assert(other.temporary(),'temporary choice unavailable');assert(!await other.flush(),'failed restore wrote');}
          finally {Module.IDBFS.getDB=original;await other.dispose();FS.unmount(other.info().root);}
          return 'PASS: access failure blocks engine and cannot overwrite earlier saves';
        """)
        save('access-failure',result)
        navigate(roots[3])
        run(helpers+"""
          FS.writeFile(path,config());S.fileClosed(path);assert(await S.flush(),'seed failed');
          await put('/game/immutable.bin',{mode:0o100666,timestamp:new Date(),contents:new TextEncoder().encode('BAD')});
        """)
        navigate(roots[3])
        result=run(helpers+"""
          assert(S.info().state==='blocked','unexpected database key accepted');
          assert(FS.readFile('/game/immutable.bin',{encoding:'utf8'})==='unchanged fixture resource','corrupt key escaped mount');
          return 'PASS: unexpected path rejected before IDBFS populate; resource intact';
        """)
        save('unexpected-path',result)
        if args.extended:
            navigate(prefix+'-extended')
            result=run(helpers+"""
              const root=S.info().root;await S.dispose();FS.unmount(root);
              let unknown;const reachedUnknown=new Promise(r=>unknown=r);
              const next=createNfsUserStorage(Module,{root,saveWatchdogMs:1,strictTransactions:true,changed:i=>{if(i.outcomeUnconfirmed)unknown();}});
              Module.nfsUserStorage=next;assert(await next.initialize(),'fresh isolated init');
              const original=FS.syncfs.bind(FS);let entered,release,syncs=0,active=0,maximum=0;
              const gate=new Promise(r=>entered=r);let hold=true;
              FS.syncfs=(populate,cb)=>{if(populate)return original(true,cb);++syncs;++active;maximum=Math.max(maximum,active);
                const commit=()=>original(false,e=>{--active;cb(e);});if(hold){hold=false;release=commit;entered();}else commit();};
              try {
                FS.writeFile(path,config());next.fileClosed(path);const writing=next.flush();await gate;await reachedUnknown;
                assert(next.info().state==='save-uncertain'&&next.info().operationPending,'watchdog cancelled or hid operation');
                assert(!await next.retry()&&syncs===1,'uncertain retry overlapped');
                const b=FS.readFile(path);b[32]=99;FS.writeFile(path,b);next.fileClosed(path);
                assert(!await next.retry()&&syncs===1,'new close overlapped uncertain save');
                release();assert(await writing,'late completion failed');
                assert(maximum===1&&syncs===2&&next.info().savedRevision===2,'serialized drain/ack failed');
                assert(next.info().state==='ready'&&!next.info().outcomeUnconfirmed,'late result did not settle');
              } finally {FS.syncfs=original;}
              return 'PASS: informational watchdog, no overlap, late completion and queued newer snapshot';
            """)
            save('uncertain-save',result)
            result=run(helpers+"""
              const database=await db(),before=(await entry(S.info().root+'/files/fedata/config/config.dat')).contents.slice();
              const original=database.transaction.bind(database);let aborted=0;
              database.transaction=(names,mode,...rest)=>{const tx=original(names,mode,...rest);if(mode==='readwrite'){++aborted;queueMicrotask(()=>tx.abort());}return tx;};
              try {const b=FS.readFile(path);b[32]=100;FS.writeFile(path,b);S.fileClosed(path);assert(!await S.flush(),'aborted transaction reported success');}
              finally {database.transaction=original;}
              const after=(await entry(S.info().root+'/files/fedata/config/config.dat')).contents;
              assert(aborted>0&&before.every((v,i)=>after[i]===v),'real transaction abort lost earlier commit');
              assert(S.info().state==='save-error'&&S.info().pending===1,'aborted pending bytes lost');
              assert(await S.retry(),'abort retry failed');
              return 'PASS: real IndexedDB transaction.abort preserves old committed bytes; explicit retry succeeds';
            """)
            save('real-transaction-abort',result)
            result=run(helpers+"""
              const database=await db(),key=S.info().root+'/files/fedata/config/config.dat';
              const before=(await entry(key)).contents.slice(),original=database.transaction.bind(database);let injected=0;
              database.transaction=(names,mode,...rest)=>{const tx=original(names,mode,...rest);if(mode==='readwrite'){
                const objectStore=tx.objectStore.bind(tx);tx.objectStore=name=>{const store=objectStore(name),put=store.put.bind(store);
                  store.put=(value,k)=>{if(String(k).endsWith('/manifest.json')){++injected;return store.add(value,k);}return put(value,k);};return store;};
              }return tx;};
              try {const b=FS.readFile(path);b[32]=101;FS.writeFile(path,b);S.fileClosed(path);assert(!await S.flush(),'request error accepted');}
              finally {database.transaction=original;}
              const after=(await entry(key)).contents;
              assert(injected===1&&before.every((v,i)=>v===after[i]),'failed request partially overwrote previous snapshot');
              assert(S.info().state==='save-error'&&!S.info().operationPending,'request failure not terminal');
              assert(await S.retry(),'request-error retry failed');
              return 'PASS: actual ConstraintError aborts whole IDBFS write; old payload preserved, terminal result before retry';
            """)
            save('request-error-atomicity',result)

            result=run(helpers+"""
              const root=S.info().root;
              const other=createNfsUserStorage(Module,{root});assert(!await other.initialize(),'same namespace lock accepted');await other.dispose();
              await S.dispose();FS.unmount(root);
              const third=createNfsUserStorage(Module,{root});assert(await third.initialize(),'released lock unavailable');Module.nfsUserStorage=third;
              assert(Object.keys(Module.IDBFS.dbs).every(name=>name.startsWith('/nfs3-storage-test-')),'user namespace opened');
              return 'PASS: actual Web Locks exclusion, release/reacquire, only isolated test databases';
            """)
            save('lock-lifecycle',result)
            # Two actual Safari tabs, same isolated namespace. No game/profile DB.
            lock_root=prefix+'-extended'
            first=request(base+'/window')
            second=request(base+'/window/new',{'type':'tab'})['handle']
            request(base+'/window',{'handle':second});navigate(lock_root)
            assert js("return Module.nfsUserStorage.info().state")=='blocked'
            save('cross-tab-exclusion','PASS: second Safari tab refused the held test namespace')
            request(base+'/window',{'handle':first});request(base+'/window',method='DELETE')
            request(base+'/window',{'handle':second})
            assert run("const q=await navigator.locks.query();return !q.held.some(l=>l.name==='nfs3-storage:'+"+json.dumps(lock_root)+");"),'closed tab retained lock'
            navigate(lock_root)
            assert js("return Module.nfsUserStorage.info().state")=='ready'
            save('cross-tab-release','PASS: closing first tab releases actual Web Lock; second tab reload restores test data')

        print('SAFARI-STORAGE-TEST-PASS; evidence:',output,flush=True)
        return 0
    finally:
        (output/'evidence.json').write_text(json.dumps(evidence,indent=2)+'\n')
        # Deliberately do not touch any real saves. Synthetic DBs may remain as
        # evidence after a failure; their unique names can be removed separately.
        if not args.session:
            request(base,method='DELETE')


if __name__=='__main__':
    raise SystemExit(main())
