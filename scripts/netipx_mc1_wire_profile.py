"""Read-only markers for the original HOST type-6 producer and peer calls."""


import re


def instrument(source, part):
    def replace_once(anchor, replacement):
        nonlocal source
        if source.count(anchor) != 1:
            raise ValueError(f"{part}: missing original word or callsite {anchor!r}")
        source = source.replace(anchor, replacement)

    def work_after(pc, event, value):
        anchor = re.compile(rf'^    // {pc} [^\n]*\n    [^\n]*;\n', re.MULTILINE)
        match, = anchor.finditer(source)
        replace_once(match[0], match[0] + f"    mc1_wire::work(mc1_wire::Work::{event}, {value});\n")

    if part == "nfs3hp.30.cpp":
        anchor = "void Application::sub_4c60c0(WinApplication* app, x86::CPU& cpu)\n{\n"
        replace_once(anchor, anchor + "    mc1_wire::InputScope observed(app, cpu);\n")
        anchor = ("    // 004c695b  ff0504015600           -inc dword ptr [0x560104]\n"
                  "    (app->getMemory<x86::reg32>(x86::reg32(5636356) /* 0x560104 */))++;")
        replace_once(anchor, anchor + "\n    mc1_wire::credit(app->getMemory<x86::reg32>(0x560104));")
        work_after("004c4a9c", "worldStep", "app->getMemory<x86::reg32>(0x7d3684)")
        work_after("004c6790", "remoteCommand", "cpu.ebx")
        work_after("004c663b", "remoteCredit", "app->getMemory<x86::reg32>(0x560104)")
        branch = ("    // 004c52cc  0f8c9c010000           -jl 0x4c546e\n"
                  "    if (cpu.flags.sf != cpu.flags.of)\n    {\n"
                  "        goto L_0x004c546e;\n    }\n")
        replace_once(branch, branch.replace("        goto ", "        mc1_wire::creditGate(true, app->getMemory<x86::reg32>(0x7d36b0), app->getMemory<x86::reg32>(0x560104));\n        goto ")
                     + "    mc1_wire::creditGate(false, app->getMemory<x86::reg32>(0x7d36b0), 0);\n")
    elif part == "nfs3hp.27.cpp":
        anchor = ("    // 004a6369  e8a2ef0400             -call 0x4f5310\n"
                  "    cpu.esp -= 4;\n    sub_4f5310(app, cpu);\n    if (cpu.terminate) return;")
        replace_once(anchor, """    {
        mc1_wire::PeerScope observed(cpu.edi);
    """ + anchor + "\n    }")
    elif part == "nfs3hp.7.cpp":
        work_after("0042dc7f", "timerPulse", "app->getMemory<x86::reg32>(0x5efdf8)")
        work_after("0042dca0", "timerSignal", "cpu.esi")

    site = re.compile(
        r"^    // ([0-9a-f]{8}) +[0-9a-f]+ +-call (?:dword ptr \[0x534(?:4b8|588)\]|0x4eb3[45]0) *\n"
        r"(    cpu\.ip = [^\n]*;\n)?    cpu\.esp -= 4;\n"
        r"    (?:app->dynamic_call\(cpu\.ip, cpu\)|sub_4eb3[45]0\(app, cpu\));\n"
        r"    if \(cpu\.terminate\) return;", re.MULTILINE,
    )
    def wrap(match):
        return "    {\n        mc1_wire::SiteScope trace(0x" + match[1] + ");\n" + match[0] + "\n    }"

    source = site.sub(wrap, source)
    return '#include "mc1_wire_audit.h"\n' + source
