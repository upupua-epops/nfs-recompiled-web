"""Pinned loader/resource evidence; no browser or user database access."""
import importlib.util
from pathlib import Path
import struct
import sys
import unittest
ROOT = Path(__file__).resolve().parents[1]
sys.path[:0] = [str(ROOT / 'scripts'), str(ROOT / 'disasm')]
from disasm import pefile
from fog_menu_resources import strings
from modern_inputs import fingerprint, LAYOUT
spec = importlib.util.spec_from_file_location('defaults_adapter', ROOT / 'scripts/prepare-graphics-defaults-profile.py')
adapter = importlib.util.module_from_spec(spec);spec.loader.exec_module(adapter)


class GraphicsDefaults(unittest.TestCase):
    def setUp(self):
        self.path = ROOT / 'local/resource-audit-egqtxajs/patch-files/nfs3.exe'
        if not self.path.exists(): self.skipTest('Pinned local Modern executable required')
        self.assertEqual(fingerprint(self.path), LAYOUT['binaries']['nfs3.exe'])
        self.pe = pefile.PE(str(self.path))
        self.addCleanup(self.pe.close)

    def test_original_default_branch_and_valid_bypass(self):
        for pc, raw in ((0x472acb,'eb1e'),(0x472ad7,'e834020000'),(0x472adc,'e89f2d0100'),
                        (0x472ac2,'3c06'),(0x472a1a,'81fff0200000')):
            self.assertEqual(self.pe.get_data(pc-0x400000,len(bytes.fromhex(raw))), bytes.fromhex(raw))

    def test_native_option_bindings_and_labels(self):
        text = strings((ROOT/'local/web-data-glide3-five-fog-v1/fedata/text/text.eng').read_bytes())
        for table, name, field, labels in (
            (0x5566cc,'carchrome',0x6fbc24,['Off','On']),
            (0x5566e0,'carlight',0x6fbc20,['Off','On']),
            (0x5566f4,'cardetail',0x6fbc1c,['High','Medium','Low']),
            (0x556564,'mirrorlevel',0x6fd1d8,['High','Medium','Low']),
            (0x556730,'viewlevel',0x6fbc28,['Full','Far','Medium','Close']),
            (0x55671c,'hrzlevel',0x6fbc2c,['High','Low','Off']),
            (0x556708,'sfxlevel',0x6fbc30,['High','Low','Off'])):
            nameptr,labelptr,_,_,binding=struct.unpack('<5I',self.pe.get_data(table-0x400000,20))
            self.assertEqual(self.pe.get_data(nameptr-0x400000,len(name)+1),name.encode()+b'\0')
            self.assertEqual(binding,field)
            ids=struct.unpack('<'+'H'*len(labels),self.pe.get_data(labelptr-0x400000,2*len(labels)))
            self.assertEqual([text[i].decode() for i in ids],labels)

    def test_reproducible_overlay_keeps_all_original_instructions(self):
        source=(ROOT/'build/modern-glide3-game-generation-1080-v1/nfs3hp.20.cpp').read_text()
        out=adapter.adapt(source)
        self.assertEqual(out.count(adapter.HOOK),2)
        self.assertEqual(out.removeprefix(adapter.INCLUDE).replace(adapter.HOOK,''),source)
        with self.assertRaises(ValueError): adapter.adapt(out)
        with self.assertRaises(ValueError): adapter.adapt(source.replace('00472adc','00472add',1))


if __name__ == '__main__': unittest.main()
