"""Install the validated graphical work boundaries in the Modern browser translation."""
import argparse
import hashlib
from pathlib import Path
import re


def before(source, pc, code, expected=1):
    marker = re.compile(rf"(?m)^    // {pc:08x}  ")
    if len(marker.findall(source)) != expected:
        raise ValueError(f"unexpected number of call sites at {pc:#x}")
    return marker.sub(lambda match: code + "\n" + match[0], source)


def replace(source, old, new):
    if source.count(old) != 1:
        raise ValueError(f"unexpected translated draw boundary: {old[:100]!r}")
    return source.replace(old, new, 1)


def prepare(name, source):
    if name == "nfs3hp.25.cpp":
        source = before(source, 0x49dff0,
                        "    if (scene_split::suppressPolygonList()) goto L_skip_vehicle_polygons;")
        source = before(source, 0x49e047, "L_skip_vehicle_polygons:")
    elif name == "nfs3hp.28.cpp":
        source = before(source, 0x4bb4df, """    {
        const auto nativeLod = int32_t(uint32_t(cpu.edx));
        const auto actor = uint32_t(cpu.edi);
        const auto chosen = conversion_lod::dispatch(*app, actor, uint32_t(cpu.ebx), nativeLod);
        if (nativeLod == 0 && chosen > 0 &&
            conversion_lod::word(*app, actor + 0x8c0) != conversion_lod::word(*app, conversion_lod::tickAddress)) {
            // Preserve High's two native wheel jitter updates when using a reduced mesh.
            const x86::CPU saved = cpu;
            for (unsigned axle = 0; axle < 2; ++axle) {
                cpu.eax = actor;
                cpu.edx = axle;
                cpu.esp -= 4;
                sub_4b90e0(app, cpu);
                if (cpu.terminate) return;
            }
            cpu = saved;
        }
        cpu.edx = chosen;
    }""")
        source = before(source, 0x4bb974, "    conversion_lod::corners(*app);")
    elif name == "nfs3hp.29.cpp":
        source = replace(source, "void Application::sub_4bbba0(WinApplication* app, x86::CPU& cpu)\n{\n",
                         "void Application::sub_4bbba0(WinApplication* app, x86::CPU& cpu)\n{\n"
                         "    scene_split::Vehicle vehicle;\n")
        source = before(source, 0x4bbbde, "    conversion_lod::begin(*app, uint32_t(cpu.ecx));")
        source = before(source, 0x4bbbe3,
                        "    conversion_lod::finish(*app, uint32_t(cpu.ecx), int32_t(uint32_t(cpu.eax)));")
        for pc, view in ((0x4bc6dd, 1), (0x4bc717, 2)):
            source = before(source, pc, f"    stable::view({view});", expected=2)
        mirror = "    if (cpu.terminate) return;\nL_0x004bc777:"
        if source.count(mirror) != 2:
            raise ValueError("unexpected rear-camera completion sites")
        source = source.replace(mirror, "    if (cpu.terminate) return;\n    stable::view(4);\nL_0x004bc777:")
        source = before(source, 0x4bc7a2, "    stable::notePauseFrameDrawn();", expected=2)
    elif name == "nfs3hp.30.cpp":
        source = replace(source, "void Application::sub_4c48d0(WinApplication* app, x86::CPU& cpu)\n{\n",
                         "void Application::sub_4c48d0(WinApplication* app, x86::CPU& cpu)\n{\n"
                         "    adaptive::World workload(race_scope::canReduce(*app));\n")
        source = before(source, 0x4c52ae, "    adaptive::noteTarget(*app);")
        native = re.compile(r"(?m)^    // 004c547c  e8ff71ffff[^\n]+\n"
                            r"    cpu\.esp -= 4;\n    sub_4bc680\(app, cpu\);\n"
                            r"    if \(cpu\.terminate\) return;\n")
        match = native.search(source)
        if not match:
            raise ValueError("unexpected native render dispatch")
        draw = """    {
        scene_split::Frame frame(*app);
        const bool racing = conversion_lod::raceView(*app);
        const bool complete = racing && !scene_split::omit;
        glide_batch::Scene batch(complete);
        if (glide_batch::active > final_perf::reviewLanes)
            glide_batch::active = final_perf::reviewLanes;
        final_perf::Scene profile(racing, complete, conversion_lod::word(*app, conversion_lod::tickAddress));
        conversion_lod::Scene lod(*app, complete);
        stable::Proof image(*app);
""" + "".join("    " + line for line in match[0].splitlines(True)) + """        image.finish();
    }
"""
        source = replace(source, match[0], draw)
    elif name == "nfs3hp.31.cpp":
        return '#include "conversion_speech_queue.h"\n' + before(
            source, 0x4c85f4, "    conversion_speech_queue::boundLevel(*app, cpu);")
    else:
        raise ValueError(f"unsupported race performance translation: {name}")
    return ('#include "selection.h"\n#include "split.h"\n#include "stable.h"\n#include "scope.h"\n'
            + source)


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("source", type=Path)
    parser.add_argument("output", type=Path)
    parser.add_argument("pe", type=Path)
    args = parser.parse_args()
    with args.pe.open("rb") as executable:
        if hashlib.file_digest(executable, "sha256").hexdigest() != (
                "240a083a78ac3b836f0bdf3fe643a1c6568c12eefa5a186a2f6edd808596dca6"):
            parser.error("unsupported Modern executable")
    result = prepare(args.source.name, args.source.read_text())
    args.output.parent.mkdir(parents=True, exist_ok=True)
    args.output.write_text(result)


if __name__ == "__main__":
    main()
