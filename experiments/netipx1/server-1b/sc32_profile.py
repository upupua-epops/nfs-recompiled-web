"""Size and bound both native schedulers in the isolated traffic profile."""
from pathlib import Path

def instrument(source, unit, read_pe):
    def insert(pc, raw, code):
        nonlocal source
        marker = f"    // {pc:08x}  {raw} "
        if source.count(marker) != 1 or read_pe(pc, len(raw) // 2).hex() != raw:
            raise ValueError(f"unexpected scheduler boundary at {pc:#x}")
        source = source.replace(marker, code + marker)

    if unit == 30:
        insert(0x4c4660, "e88b9bffff", """    {
        const uint32_t vehicles = app->getMemory<uint32_t>(0x6fd510);
        if (!vehicles || vehicles > ipx17d::capacity) {
            std::fprintf(stderr, "[sc32-rejected] unsupported vehicle total=%u\\n", vehicles);
            std::abort();
        }
        cpu.edx = ipx17d::sc32::capacityFor(vehicles, app->getMemory<uint32_t>(0x6fd3a0) == 0);
    }
""")
        insert(0x4c4676, "e8759bffff", """    {
        const uint32_t vehicles = app->getMemory<uint32_t>(0x6fd510);
        if (!vehicles || vehicles > ipx17d::capacity) {
            std::fprintf(stderr, "[sc64-rejected] unsupported vehicle total=%u\\n", vehicles);
            std::abort();
        }
        cpu.edx = ipx17d::sc64::capacityFor(vehicles);
    }
""")
    elif unit == 29:
        insert(0x4be250, "56", """    if (cpu.eax && cpu.eax == uint32_t(app->getMemory<uint32_t>(0x7d3690))) {
        const uint32_t capacity = app->getMemory<uint32_t>(cpu.eax);
        const uint32_t count = app->getMemory<uint32_t>(cpu.eax + 4);
        if (!ipx17d::sc32::canInsert(capacity, count)) {
            std::fprintf(stderr, "[sc32-rejected] count=%u capacity=%u\\n", count, capacity);
            std::abort();
        }
    } else if (cpu.eax && cpu.eax == uint32_t(app->getMemory<uint32_t>(0x7d368c))) {
        const uint32_t capacity = app->getMemory<uint32_t>(cpu.eax);
        const uint32_t count = app->getMemory<uint32_t>(cpu.eax + 4);
        if (!ipx17d::sc64::canInsert(capacity, count)) {
            std::fprintf(stderr, "[sc64-rejected] count=%u capacity=%u\\n", count, capacity);
            std::abort();
        }
    }
""")
    else:
        raise ValueError(f"unexpected scheduler translation unit {unit}")
    return '#include "sc32_capacity.h"\n' + source


def apply_host(command, output, read_pe):
    for unit in (29, 30):
        index, = [i for i, p in enumerate(command) if isinstance(p, Path) and
                  p.name == f"nfs3hp.{unit}.traffic_storage.cpp"]
        old = command[index]
        patched = output / f"nfs3hp.{unit}.sc32.cpp"
        patched.write_text(instrument(old.read_text(), unit, read_pe))
        command[index] = patched
