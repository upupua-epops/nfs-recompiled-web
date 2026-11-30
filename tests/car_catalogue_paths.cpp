#include <cassert>
#include <cstdio>
#include <cstring>
#include "catalogue-paths.inc"

static unsigned copiedGuids;
static constexpr uint32_t sourceGuid = 0x900000;
void Application::sub_439520(WinApplication*, x86::CPU& cpu)
{
    ++copiedGuids;
    cpu.eax = sourceGuid;
}
void Application::sub_4e0640(WinApplication* app, x86::CPU& cpu)
{
    std::memset(&app->getMemory<uint8_t>(cpu.eax), uint8_t(cpu.edx), cpu.ebx);
}

int main()
{
    win32::WinApplication app;
    auto word = [&app](uint32_t address) -> uint32_t& { return app.getMemory<uint32_t>(address); };
    using Gate = bool (*)(win32::WinApplication*, x86::CPU&);
    const Gate race[] = {gate_40a0eb, gate_413c49, gate_413d7c, gate_413ec7, gate_41405c, gate_478200};
    for (unsigned model : {0u, 49u, 50u, 62u, 63u, 64u, 65u, 95u, 96u}) {
        for (unsigned role : {1u, 2u, 3u, 4u, 5u, 0u}) {
            x86::CPU cpu{};
            cpu.ebp = 0x910000;
            word(cpu.ebp - 4) = 0;
            cpu.edx = cpu.edi = cpu.ecx = model;
            // Each gate receives the native configuration used at its callsite.
            for (unsigned config : {0x6fd52cu, 0x6fd598u, 0x6fd670u}) {
                config = car_catalogue::configurationAddress(config);
                word(config + 0x14) = model;
                word(config + 0x18) = role;
            }
            app.getMemory<uint16_t>(car_catalogue::driverLabels + 2 * model) =
                model < 65 ? car_catalogue::labelBase + model : 0;
            const bool native = model < 50;
            const bool extended = model < 65 && (role & 3) && !(role & 4);
            for (unsigned i = 0; i < 6; ++i) {
                cpu.eax = i == 5 ? 0x6fd52c - 0x19ec : 0;
                assert(race[i](&app, cpu) == (native || extended));
            }
            assert(gate_4c9651(&app, cpu) == (model < 65));
            assert(gate_4c973c(&app, cpu) == (model < 65));
        }
    }
    // Actual translated serializer, with only descriptor lookup and memset doubled.
    // Real GUID bytes for a047; traffic retains EA's FF sentinel.
    std::memcpy(&app.getMemory<uint8_t>(sourceGuid), "NFS3WEBADDONa047", 16);
    for (uint32_t snapshot : {0x920000u, 0x6fbb40u}) {
    for (unsigned model : {5u, 49u, 50u, 62u, 63u, 65u}) {
        for (unsigned role : {1u, 2u, 4u}) {
            x86::CPU cpu{};
            cpu.esp = 0x930000;
            cpu.eax = snapshot;
            word(snapshot) = 0x20f0;
            word(snapshot + 0x19d0) = 1;
            const uint32_t config = car_catalogue::configurationAddress(snapshot + 0x19ec);
            word(config + 0x14) = model;
            word(config + 0x18) = role;
            std::memset(&app.getMemory<uint8_t>(config), 0, 16);
            copiedGuids = 0;
            Application::sub_4781b0(&app, cpu);
            const bool expectGuid = model < 50 || (model < 65 && role != 4);
            assert(copiedGuids == unsigned(expectGuid));
            assert(cpu.eax == 1 && cpu.esp == 0x930004);
            if (expectGuid)
                assert(std::memcmp(&app.getMemory<uint8_t>(config),
                                   &app.getMemory<uint8_t>(sourceGuid), 16) == 0);
            else
                for (unsigned i = 0; i < 16; ++i)
                    assert(app.getMemory<uint8_t>(config + i) == 0xff);
        }
    }
    }
    std::puts("PASS: 432 translated audio/serialization decisions; 36 native GUID copies/sentinels in live/replay images; stock traffic unchanged");
}
