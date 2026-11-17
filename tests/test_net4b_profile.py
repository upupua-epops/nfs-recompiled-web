"""NET-4B profile isolation; real EA lifecycle is tested by the Node/WASM harness."""
from pathlib import Path
import unittest
ROOT=Path(__file__).resolve().parents[1]
class Profile(unittest.TestCase):
 def test_opt_in(self):
  text=(ROOT/'CMakeLists.txt').read_text()
  self.assertIn('option(NFS_NET4B_THREE_LOBBY',text)
  self.assertIn('no three-player race admission" OFF)',text)
  self.assertIn('NOT NFS_NET3_AUTOMATIC_ROLE OR NOT NFS_GLIDE3_GAME_PREVIEW OR NFS_GLIDE3_PERSISTENT_STORAGE',text)
 def test_endpoint_only(self):
  text=(ROOT/'experiments/net1/guest.cpp').read_text()
  self.assertIn('#if defined(NFS_NET4B_THREE_LOBBY)\n  attrs.url="ws://127.0.0.1:8004/net1";',text)
  self.assertIn('#elif defined(NFS_NET3_AUTOMATIC_ROLE)\n  attrs.url="ws://127.0.0.1:8003/net1";',text)
 def test_manifest(self):
  text=(ROOT/'scripts/stage-glide3-game-preview.py').read_text()
  self.assertIn("assert net3 and not persistent",text)
  self.assertIn("'raceAdmissionUnchanged':True",text)
 def test_launcher_lobby_only(self):
  text=(ROOT/'cmake/Web.cmake').read_text()
  self.assertIn('Lobby only: do not start a race.',text)
  self.assertIn('ws://127.0.0.1:8004/net1',text)
 def test_harness_native_initialization_and_leave(self):
  text=(ROOT/'tests/net4b_lobby.cpp').read_text()
  self.assertIn('invoke(0x4f1c70);invoke(0x48eff0,128)',text)
  self.assertIn('case 6:result=invoke(0x4a65e0)',text)
  self.assertNotIn('case 6:result=invoke(0x49eed0)',text)
 def test_exact_session_comparison(self):
  text=(ROOT/'scripts/run-net4b-lobby.cjs').read_text()
  self.assertIn('sessionRaw.slice(0,200)',text)
  self.assertIn('c.state.optionsRaw===h.state.optionsRaw',text)
  self.assertIn('client1-rejoined.json',text)
if __name__=='__main__':unittest.main()
