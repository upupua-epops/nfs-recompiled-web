#!/usr/bin/env python3
"""Exercise the real translated batch routines with controlled renderer ownership."""

import os
from pathlib import Path
import subprocess
import tempfile


ROOT = Path(__file__).resolve().parents[1]
if os.environ.get('NFS_TEST_GENERATION'):
    GEN = Path(os.environ['NFS_TEST_GENERATION'])
elif os.environ.get('NFS_VOICE_PREPARED'):
    GEN = Path(os.environ['NFS_VOICE_PREPARED']) / 'headless-translation'
elif os.environ.get('NFS_VOICE_BASE'):
    # Explicit compatibility with archived controls, never an implicit local fallback.
    GEN = Path(os.environ['NFS_VOICE_BASE']) / 'inputs/build/headless-bootstrap-generation-v1'
else:
    raise SystemExit('Set NFS_TEST_GENERATION to a generated Modern translation; see README.md.')
SDK = Path(os.environ.get('NFS_EMSDK', ROOT / '.build-tools/emsdk'))
HOST = ROOT / 'experiments/netipx1/server-1b'


def function(source, anchor):
    assert source.count(anchor) == 1
    start = source.index(anchor)
    end = source.index('\n}\n', start) + 2
    return source[start:end]


def translation(unit, entry):
    source = (GEN / f'nfs3hp.{unit}.cpp').read_text()
    return function(source, f'void Application::sub_{entry}(WinApplication* app, x86::CPU& cpu)').replace(
        'void Application::', 'void ', 1)


HARNESS = r'''
#include <cpu.h>
#include <cassert>
#include <cstdio>
#include <stdexcept>
#include <vector>

namespace win32 {
struct MemMap {
    static bool containsRange(uint32_t base, uint32_t length) {
        return base >= 0x1000 && uint64_t(base) + length <= 0x900000;
    }
};
struct WinApplication {
    std::vector<uint32_t> memory = std::vector<uint32_t>(0x900000 / 4);
    template<class T> T& getMemory(uint32_t addr) {
        static_assert(sizeof(T) == 4);
        assert(MemMap::containsRange(addr, 4) && addr % 4 == 0);
        return reinterpret_cast<T&>(memory[addr / 4]);
    }
};
}
namespace frdprobe {
struct CpuTextureApp : win32::WinApplication {
    uint32_t owned = 0;
    bool ownsTextureDescriptor(uint32_t value) const { return owned && owned == value; }
};
}
using win32::WinApplication;
struct Selection { uint32_t handle; };
void sub_431900(WinApplication*, x86::CPU& cpu) {
    assert(cpu.eax == 1);
    throw Selection{cpu.edx};
}
void sub_4d5840(WinApplication*, x86::CPU&) { throw std::logic_error("unexpected geometry"); }
void sub_4c1e20(WinApplication*, x86::CPU&) { throw std::logic_error("unexpected draw"); }
void sub_4ea4f0(WinApplication*, x86::CPU&) { throw std::logic_error("unexpected copy"); }
[[noreturn]] void blocked(WinApplication*, x86::CPU&, const char* why) { throw std::logic_error(why); }
double emscripten_get_now() { return 0; }
namespace headless {
[[noreturn]] void unavailable(WinApplication* app, x86::CPU& cpu, const char* why) { blocked(app, cpu, why); }
}
namespace frdprobe {
bool liveNativeRace = true;
#include "initialize-hometown-descriptor-tail.inc"
}
'''

CASES = r'''
uint32_t call(WinApplication* app, x86::CPU& cpu, uint32_t entry) {
    const auto old = cpu;
    cpu.esp -= 4;
    switch (entry) {
        case 0x49bc80: sub_49bc80(app, cpu); break;
        case 0x49be40: sub_49be40(app, cpu); break;
        case 0x4d1310: sub_4d1310(app, cpu); break;
        default: throw std::logic_error("unexpected guest entry");
    }
    assert(cpu.esp == old.esp && cpu.efs == old.efs && !cpu.terminate);
    const auto result = cpu.eax;
    cpu = old;
    return result;
}

#include "restore-frontend-batches.inc"

int main() {
    frdprobe::CpuTextureApp app;
    x86::CPU cpu{};
    cpu.esp = 0x8f0000;
    cpu.efs = 0x141000;
    auto word = [&](uint32_t addr) -> uint32_t& { return app.getMemory<uint32_t>(addr); };
    constexpr uint32_t first = 0x7f74c0, second = 0x81b4d0, panel = 0x749a38, overlay = 0x700248;
    constexpr uint32_t retired = 0x3d6a000;
    auto pending = [&](uint32_t batch, uint32_t descriptor) {
        word(batch) = descriptor;
        word(batch + 8) = 4;
        word(batch + 0xc) = 4;
    };
    auto selection = [&](uint32_t batch) {
        auto draw = cpu;
        draw.eax = batch;
        try { call(&app, draw, 0x49be40); }
        catch (const Selection& effect) { return effect.handle; }
        return 0u;
    };
    pending(first, retired);
    pending(second, retired + 0x1000);
    pending(panel, 0x3e52000);
    pending(overlay, 0x3e52000);
    word(first - 4) = word(second - 4) = word(second + 0x24010) = 0x42;
    assert(selection(first) == retired && selection(second) == retired + 0x1000);
    assert(selection(panel) == 0x3e52000 && selection(overlay) == 0x3e52000);
    cpu.eax = 3;
    cpu.edx = 4;
    restoreRetiredFrontendBatches(&app, cpu);
    assert(cpu.eax == 3 && cpu.edx == 4 && cpu.efs == 0x141000 && cpu.esp == 0x8f0000);
    for (const auto batch : {first, second, panel, overlay}) {
        assert(!word(batch) && !word(batch + 8) && !word(batch + 0xc));
        assert(word(batch + 4) == 4095 && !selection(batch));
    }
    assert(word(first - 4) == 0x42 && word(second - 4) == 0x42 && word(second + 0x24010) == 0x42);

    // The retained path leaves any currently owned batch intact. Loading
    // can later publish and bind its font using the unmodified initializer.
    app.owned = 0x3d6b000;
    pending(second, app.owned);
    pending(panel, app.owned);
    restoreRetiredFrontendBatches(&app, cpu);
    assert(word(second + 8) == 4 && word(second + 0xc) == 4 && selection(second) == app.owned);
    assert(word(panel + 8) == 4 && word(panel + 0xc) == 4 && selection(panel) == app.owned);
    word(0x83f6ac) = word(0x83f6d8) = app.owned;
    call(&app, cpu, 0x4d1310);
    for (const auto batch : {first, second}) {
        assert(word(batch) == app.owned && !word(batch + 8) && !word(batch + 0xc));
    }
    std::puts("RETIRED-FRONTEND-BATCHES-PASS");

    constexpr uint32_t table = 0x350000, original = 0x2210221;
    const auto slot = [&](unsigned i) -> uint32_t& { return word(table + 44*i + 4); };
    word(0x5dd858) = table;
    for (unsigned i = 175; i <= 180; ++i) {
        slot(i) = original;
        word(table + 44*i + 8) = 0x42;
    }
    word(0x5dd854) = 175;
    frdprobe::initializeUnusedHometownDescriptors(&app, cpu);
    word(0x6fd4ac) = 1;
    word(0x5dd854) = 176;
    frdprobe::initializeUnusedHometownDescriptors(&app, cpu);
    for (unsigned i = 175; i <= 180; ++i) assert(slot(i) == original);
    word(0x6fd4ac) = 0;
    frdprobe::initializeUnusedHometownDescriptors(&app, cpu);
    for (unsigned i = 175; i <= 180; ++i) {
        assert(slot(i) == (i >= 176 && i <= 179 ? 0 : original));
        assert(word(table + 44*i + 8) == 0x42);
    }
    std::puts("HOMETOWN-UNUSED-DESCRIPTORS-PASS");
}
'''

with tempfile.TemporaryDirectory(prefix='nfs-glyph-test-') as tmp:
    temp = Path(tmp)
    cpp = temp / 'glyphs.cpp'
    for include, source, anchor in (
        ('initialize-hometown-descriptor-tail.inc', 'frd_block_observer.h',
         'inline void initializeUnusedHometownDescriptors('),
        ('restore-frontend-batches.inc', 'simhts_probe.cpp',
         'void restoreRetiredFrontendBatches(win32::WinApplication* app, x86::CPU& cpu)\n{'),
    ):
        (temp / include).write_text(function((HOST / source).read_text(), anchor) + '\n')
    cpp.write_text('\n'.join((HARNESS, translation(25, '49bc80'), translation(25, '49be40'),
                              translation(33, '4d1310'), CASES)))
    executable = temp / 'glyphs.js'
    subprocess.run([str(SDK / 'upstream/emscripten/em++'), '-std=c++17', '-O2',
                    '-msimd128', '-msse2', '-fexceptions', '-I', str(ROOT / 'include'),
                    str(cpp), '-o', str(executable)], check=True)
    subprocess.run([str(SDK / 'node/24.19.0_64bit/bin/node'), str(executable)], check=True)
