"""Check source generation order and pinned native explicit/max preference branch."""
import os
from pathlib import Path
import sys
import tempfile
import unittest

sys.dont_write_bytecode=True
ROOT=Path(__file__).resolve().parents[1]
sys.path[:0]=[str(ROOT),str(ROOT/'disasm'),str(ROOT/'scripts')]
from capstone import Cs,CS_ARCH_X86,CS_MODE_32
from disasm.application import Application
from disasm.subroutine import Subroutine


class VideoSelectionGeneration(unittest.TestCase):
    def test_mode_hook_follows_native_store(self):
        decoder=Cs(CS_ARCH_X86,CS_MODE_32);decoder.detail=True
        blob=bytes.fromhex('c70518bc6f00ff7fff7fc3') # MOV sentinel, RET.
        app=Application.__new__(Application);app.application_name='fixture'
        app.sections=[(blob,0x401000,len(blob),b'_code',True,True)]
        app.entry_point=0x401000;app.dll_imports=[]
        app.read_section_data=lambda section,start,end:blob[start-0x401000:end-0x401000]
        routine=Subroutine(app,0,b'',b'',[],False)
        routine.instructions=list(decoder.disasm(blob,0x401000))
        for instruction in routine.instructions:instruction.precious_flags=False
        app.subroutines=[routine]
        with tempfile.TemporaryDirectory(prefix='nfs-mode-emission-') as directory:
            before=Path.cwd()
            try:
                os.chdir(directory);app.write(web_modepoints=(0x40100a,))
            finally:os.chdir(before)
            text=(Path(directory)/'src/fixture/disassembly/fixture.0.cpp').read_text()
            store=text.index('= 2147450879') # 0x7fff7fff
            hook=text.index('nfs3hp::videoMenuEvent(*app, cpu, 0x40100a)')
            ret=text.index('// 0040100a')
            self.assertLess(store,hook);self.assertLess(hook,ret)
            self.assertIn('defined(__EMSCRIPTEN__) && defined(NFS3_MODERN_PATCH)',text)

    @unittest.skipUnless((ROOT/'local/web-data-modern/nfs3.exe').exists(),'Pinned local PE unavailable')
    def test_native_branch_and_production_points(self):
        import ast
        from disasm import pefile
        from modern_inputs import LAYOUT,fingerprint
        path=ROOT/'local/web-data-modern/nfs3.exe'
        self.assertEqual(fingerprint(path),LAYOUT['binaries']['nfs3.exe'])
        image=pefile.PE(str(path))
        try:
            self.assertEqual(image.get_data(0x44851a-0x400000,10),bytes.fromhex('c70518bc6f00ff7fff7f'))
            self.assertEqual(image.get_data(0x448524-0x400000,2),bytes.fromhex('eb22'))
            self.assertEqual(image.get_data(0x4beea8-0x400000,5),bytes.fromhex('8b06f76604')) # width*height
            self.assertEqual(image.get_data(0x538d84-0x400000,32).split(b'\0',1)[0],b'CANCEL_GRAPHICS_OPTIONS')
        finally:image.close()
        source=ast.parse((ROOT/'disassemble_nfs3hp_modern.py').read_text())
        hooks=[ast.literal_eval(k.value) for call in ast.walk(source) if isinstance(call,ast.Call)
               for k in call.keywords if k.arg=='web_modepoints']
        self.assertEqual(hooks,[(0x448342,0x4483ee,0x448508,0x448524,0x44854f)])


if __name__=='__main__':unittest.main()
