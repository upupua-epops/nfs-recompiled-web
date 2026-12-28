#pragma once

#include "conversion_asset_trial.h"

// Passive witness for the isolated Conversion laboratory. The browser HUD is
// the native consumer of this car pointer and already runs under the VM lock.
// No guest state or input is written by the witness.
namespace conversion_lifecycle_witness {

inline void observe(win32::WinApplication* app, uint32_t car, uint64_t session) {
    if constexpr (!NFS_DIAGNOSTICS) return;
    if (!car || app->getMemory<uint32_t>(0x6fd3b8) != 3 ||
        !app->getMemory<uint32_t>(0x7d3680) || !win32::MemMap::containsRange(car, 0x62c))
        return;

    const auto read = [app](uint32_t address) { return uint32_t(app->getMemory<uint32_t>(address)); };
    const auto config = read(car + 0x220);
    if (!win32::MemMap::containsRange(config, 0x1c)) return;
    conversion_asset_trial::observe(*app, car);

    struct Observation {
        uint64_t session;
        uint32_t car, ordinal, model, role, state, tickets, tick;
    };
    static Observation previous{};
    const Observation current{
        session, car, read(car + 0x1f0), read(config + 0x14),
        uint32_t(app->getMemory<uint8_t>(car + 0x200)), read(car + 0x2c4),
        read(car + 0x2c8), read(0x7d3684)
    };
    if (current.session == previous.session && current.car == previous.car &&
        current.model == previous.model && current.role == previous.role &&
        current.state == previous.state && current.tickets == previous.tickets &&
        current.tick >= previous.tick && current.tick - previous.tick < 256)
        return;

    std::fprintf(stderr,
        "[conversion-lifecycle] session=%llu tick=%u actor=%08x ordinal=%u model=%u flags=%02x "
        "state=%u tickets=%u police=%u config=%08x workspace=%08x controller=%08x\n",
        static_cast<unsigned long long>(session), current.tick, car, current.ordinal, current.model,
        current.role, current.state, current.tickets, read(0x5efd88), config, read(car + 0x528),
        read(car + 0x600));
    previous = current;
}

} // namespace conversion_lifecycle_witness
