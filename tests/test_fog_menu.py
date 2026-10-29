import struct
import sys
from pathlib import Path
import unittest
ROOT=Path(__file__).resolve().parents[1]
sys.path[:0]=[str(ROOT),str(ROOT/'scripts'),str(ROOT/'disasm')]
from fog_menu_resources import extend_text,strings,transform_menu,menu_sections,validate_menu_placement,LABELS,LANGUAGES
from disasm.fogmenu import verify_points,POINTS
from capstone import Cs,CS_ARCH_X86,CS_MODE_32
from disasm import pefile

class FogMenuResources(unittest.TestCase):
    def test_existing_language_ids_preserved_and_five_added(self):
        for language in LANGUAGES:
            path=ROOT/'local/web-data-modern/fedata/text'/('text.'+language)
            if not path.exists():self.skipTest('Local language resources missing')
            before=path.read_bytes();after=extend_text(before)
            self.assertEqual(strings(after)[:-5],strings(before))
            self.assertEqual(strings(after)[-5:],[s.encode() for s in LABELS])
            with self.assertRaises(ValueError):extend_text(after)
        for bad in (b'',struct.pack('<I',3),struct.pack('<I',0xffffffff)):
            with self.assertRaises(ValueError):strings(bad)

    def test_graphics_resources_escape_routes_and_fog_rows(self):
        menus={}
        for name,done,cancel in [('graphics.mnu','DONE_GRAPHICS_OPTIOINS','CANCEL_GRAPHICS_OPTIONS'),('advgrph.mnu','DONE_ADVGRAPHICS_OPTIOINS','CANCEL_ADVGRAPHICS_OPTIONS'),('psgraph.mnu','PSGRAPH_DONE','PSGRAPH_CANCEL')]:
            p=ROOT/'local/web-data-modern/fedata/menus'/name
            if not p.exists():self.skipTest('Local menus missing')
            original=p.read_bytes().decode('ascii')
            derived=transform_menu(name,p.read_bytes()).decode('ascii');menus[name]=derived
            self.assertIn('codelink=escape '+cancel+'\r\n',derived)
            self.assertNotIn('codelink=escape '+done+'\r\n',derived)
            expected=original.replace('codelink=escape '+done+'\r\n','codelink='+done+'\r\n').replace('codelink='+cancel+'\r\n','codelink=escape '+cancel+'\r\n')
            if name=='psgraph.mnu':
                # Removing exactly the old Fog section leaves every other row/link byte-identical.
                expected=''.join(chunk for _,fields,chunk in menu_sections(expected) if fields.get('listname')!='fog')
            self.assertEqual(derived,expected)
            with self.assertRaises(ValueError):transform_menu(name,derived.encode())
        self.assertEqual(validate_menu_placement(menus),{'graphics.mnu':0,'advgrph.mnu':1,'psgraph.mnu':0})
        advanced=menu_sections(menus['advgrph.mnu'])
        fog=[(kind,f) for kind,f,_ in advanced if f.get('listname')=='fog']
        self.assertEqual([kind for kind,_ in fog],['button','cascade'])
        self.assertEqual(fog[0][1]['buttontype'],'arrowtab')
        self.assertEqual(fog[1][1]['maxvisitem'],'5')
        buttons=[f for kind,f,_ in menu_sections(menus['graphics.mnu']) if kind=='button' and 'ypos' in f]
        self.assertEqual([int(f['ypos']) for f in buttons],list(range(9)))
        self.assertEqual(buttons[-1]['nextmenu'],'advgrph')

    def test_reject_duplicate_fog_and_changed_navigation(self):
        root=ROOT/'local/web-data-modern/fedata/menus'
        if not root.exists():self.skipTest('Local menus missing')
        menus={name:transform_menu(name,(root/name).read_bytes()).decode('ascii') for name in ('graphics.mnu','advgrph.mnu','psgraph.mnu')}
        duplicate='[button]\r\nbuttontype=arrowtab\r\nlistname=fog\r\n'
        for name in menus:
            with self.assertRaises(ValueError):validate_menu_placement({name:menus[name]+duplicate})
        with self.assertRaises(ValueError):validate_menu_placement({'advgrph.mnu':menus['advgrph.mnu'].replace('maxvisitem=5\r\nlistname=fog','maxvisitem=4\r\nlistname=fog')})
        with self.assertRaises(ValueError):validate_menu_placement({'graphics.mnu':menus['graphics.mnu'].replace('buttontype=tab\r\nypos=8','buttontype=tab\r\nypos=9')})

    def test_native_hook_boundaries_and_boolean_consumers(self):
        path=ROOT/'local/web-data-modern/nfs3.exe'
        if not path.exists():self.skipTest('Local executable missing')
        pe=pefile.PE(str(path))
        try:
            verify_points(pe,Cs(CS_ARCH_X86,CS_MODE_32))
            self.assertEqual(struct.unpack('<5I',pe.get_data(0x556924-0x400000,20))[1:],(0x5561be,0,0,0x6fd1d4))
            self.assertEqual(len(POINTS),11)
        finally:pe.close()

if __name__=='__main__':unittest.main()
