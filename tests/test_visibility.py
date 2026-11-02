import os
from pathlib import Path
import struct
import sys
import tempfile
import unittest

ROOT=Path(__file__).resolve().parents[1]
sys.path[:0]=[str(ROOT),str(ROOT/'disasm'),str(ROOT/'scripts')]
from capstone import Cs,CS_ARCH_X86,CS_MODE_32
from disasm import pefile
from disasm.application import Application
from disasm.subroutine import Subroutine
from disasm.visibility import verify_points


class VisibilityGenerator(unittest.TestCase):
    def test_hook_keeps_original_instruction_after_guard(self):
        blob=bytes.fromhex('31c0c3');decoder=Cs(CS_ARCH_X86,CS_MODE_32);decoder.detail=True
        app=Application.__new__(Application);app.application_name='fixture'
        app.sections=[(blob,0x401000,len(blob),b'_code',True,True)];app.entry_point=0x401000;app.dll_imports=[]
        app.read_section_data=lambda section,start,end:blob[start-0x401000:end-0x401000]
        routine=Subroutine(app,0,b'',b'',[],False);routine.instructions=list(decoder.disasm(blob,0x401000))
        for instruction in routine.instructions:instruction.precious_flags=True
        app.subroutines=[routine]
        with tempfile.TemporaryDirectory(prefix='visibility-hook-') as folder:
            old=Path.cwd()
            try:os.chdir(folder);app.write(web_visibilitypoints=(0x401000,))
            finally:os.chdir(old)
            source=(Path(folder)/'src/fixture/disassembly/fixture.0.cpp').read_text()
            self.assertEqual(source.count('observeModernVisibility(*app, cpu, 0x401000)'),1)
            self.assertIn('defined(NFS_WEB_VISIBILITY_TRACE)',source)
            self.assertLess(source.index('observeModernVisibility'),source.index('// 00401000'))
            self.assertIn('cpu.eax',source);self.assertIn('cpu.esp += 4',source)

    def test_pinned_labels_and_checkpoint_consumers(self):
        binary=ROOT/'local/web-data-modern/nfs3.exe';language=ROOT/'local/web-data-modern/fedata/text/text.eng'
        if not binary.exists() or not language.exists():self.skipTest('Local original resources not provided')
        pe=pefile.PE(str(binary));decoder=Cs(CS_ARCH_X86,CS_MODE_32)
        try:
            verify_points(pe,decoder);text=language.read_bytes()
            def labels(address):
                result=[]
                for i in struct.unpack('<8H',pe.get_data(address-0x400000,16)):
                    if not i:break
                    offset=struct.unpack_from('<I',text,i*4)[0]
                    result.append(text[offset:text.index(b'\0',offset)].decode('ascii'))
                return result
            self.assertEqual(labels(0x556252),['Full','Far','Medium','Close'])
            self.assertEqual(labels(0x55624a),['High','Low','Off'])
            self.assertEqual(labels(0x55623a),['High','Medium','Low'])
            for pc,target in [(0x41babd,'0x41cdc0'),(0x41ce9b,'0x41aa60')]:
                ins=next(decoder.disasm(pe.get_data(pc-0x400000,5),pc))
                self.assertEqual((ins.mnemonic,ins.op_str),('call',target))
            # Inputs of the three-point experimental audit: EDI is the signed
            # list block index, EAX the final LOD before the table stride, and
            # ZF at the final branch comes from the returned reservation.
            for pc,want in {0x41ce17:'mov dword ptr [ebp - 0x24], edx',
                            0x41ce1a:'movsx edi, word ptr [edx]',
                            0x41ce61:'fstp dword ptr [ebp - 0x20]',
                            0x41ceb5:'imul eax, eax, 0xc',
                            0x41cf42:'mov ecx, dword ptr [ebp - 0x38]',
                            0x41cf45:'test ecx, ecx'}.items():
                ins=next(decoder.disasm(pe.get_data(pc-0x400000,16),pc))
                self.assertEqual(ins.mnemonic+' '+ins.op_str,want)
        finally:pe.close()
