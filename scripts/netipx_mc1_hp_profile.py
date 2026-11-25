"""Insert read-only spans at verified Hot Pursuit and world callbacks."""
def instrument(source, part):
    def replace_once(anchor, replacement):
        nonlocal source
        if source.count(anchor) != 1:
            raise ValueError(f"{part}: missing unique native boundary {anchor!r}")
        source = source.replace(anchor, replacement)

    def scope(routine, declaration):
        anchor = f"void Application::sub_{routine}(WinApplication* app, x86::CPU& cpu)\n{{\n"
        replace_once(anchor, anchor + f"    {declaration};\n")

    if part == "nfs3hp.0.cpp":
        for routine in ("401e40", "401ff0", "405740"):
            scope(routine, f"mc1_hp::Scope observed(app, cpu, 0x{routine})")
    elif part == "nfs3hp.29.cpp":
        anchor = (
            "    // 004be3c1  ff530c                 -call dword ptr [ebx + 0xc]\n"
            "    cpu.ip = app->getMemory<x86::reg32>(cpu.ebx + x86::reg32(12) /* 0xc */);\n"
            "    cpu.esp -= 4;\n"
            "    app->dynamic_call(cpu.ip, cpu);")
        replace_once(anchor, anchor.replace("    app->dynamic_call(cpu.ip, cpu);", """    {
        mc1_hp::Scope observed(app, cpu, cpu.ip, true);
        app->dynamic_call(cpu.ip, cpu);
    }"""))
    elif part == "nfs3hp.30.cpp":
        scope("4c48d0", "mc1_hp::Tick observed(app, cpu)")
    else:
        return source
    return '#include "mc1_hp_audit.h"\n' + source
