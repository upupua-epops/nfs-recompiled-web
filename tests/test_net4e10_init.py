"""Atomic-init scope and preservation; no network or guest execution."""
from pathlib import Path
import unittest,json,hashlib,os
ROOT=Path(__file__).resolve().parents[1]
class AtomicInitScope(unittest.TestCase):
 def test_exact_guest_change(self):
  before=(ROOT/'local/net4e10-review-v1/guest-before.cpp').read_text();after=(ROOT/'experiments/net1/guest.cpp').read_text()
  a=before.index('  websocket=emscripten_websocket_new(&attrs);');b=before.index('\n }\n const auto deadline=',a)
  expected=before[:a]+'''  const int setup=socketinit::initialize(websocket,attrs,{openCallback,messageCallback,closeCallback,errorCallback});
  if(setup!=EMSCRIPTEN_RESULT_SUCCESS)return 10091;'''+before[b:]
  expected=expected.replace('#include "stream.h"','#include "stream.h"\n#include "websocket_init.h"',1)
  self.assertEqual(after,expected)
 def test_no_other_existing_source_changes(self):
  before=json.loads((ROOT/'local/net4e10-review-v1/before.json').read_text())
  for f,h in before.items():
   if f!='experiments/net1/guest.cpp':self.assertEqual(hashlib.sha256((ROOT/f).read_bytes()).hexdigest(),h,f)
 def test_one_main_proxy_and_no_event_fabrication(self):
  t=(ROOT/'experiments/net1/websocket_init.h').read_text()
  self.assertEqual(t.count('emscripten_proxy_sync('),1)
  for v in ['emscripten_proxy_get_system_queue()','emscripten_main_runtime_thread_id()','if(emscripten_is_main_runtime_thread())run(&r);','published.compare_exchange_strong(expected,s)','published.compare_exchange_strong(expected,0)']:self.assertIn(v,t)
  self.assertLess(t.index('published.compare_exchange_strong(expected,s)'),t.index('API::message(s,cb.message)'))
  self.assertLess(t.index('API::message(s,cb.message)'),t.index('API::open(s,cb.open)'))
  for token in ['cb.open(','cb.message(','cb.close(','cb.error(','sleep(','setTimeout','transport.ready','changed.notify','Hello','Message::','lockContext','unlockContext']:self.assertNotIn(token,t)
 def test_installed_sdk_local_setters(self):
  t=(Path(os.environ.get('NFS_EMSDK',ROOT/'.build-tools/emsdk'))/'upstream/emscripten/src/lib/libwebsocket.js').read_text()
  for kind in ['open','message','close','error']:
   self.assertIn('emscripten_websocket_set_on'+kind+"_callback_on_thread__proxy: 'sync'",t)
   self.assertIn('socket.on'+kind+' =',t)
if __name__=='__main__':unittest.main()
