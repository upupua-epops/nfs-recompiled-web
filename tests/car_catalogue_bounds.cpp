#include "catalogue-lookup.inc"
#include "catalogue-reference.inc"
#include <algorithm>
#include <array>
#include <climits>

int main() {
    namespace catalogue = car_catalogue;
    constexpr uint32_t first = 0x800000, stride = 0x3a4, stack = 0x900000;
    constexpr uint32_t before = catalogue::cache - 4;
    constexpr uint32_t after = catalogue::cache + 4 * catalogue::capacity;
    constexpr uint32_t witness = 0x21212121;
    const auto invoke = [](WinApplication& app, int index, bool reference) {
        x86::CPU cpu{};
        cpu.esp = stack; cpu.eax = uint32_t(index);
        cpu.ebx = 0x111; cpu.ecx = 0x222; cpu.edx = 0x333; cpu.ebp = 0x444;
        cpu.efs = 0x555; cpu.flags.eflags = 0x203;
        if (reference) ReferenceApplication::sub_439a50(&app, cpu);
        else Application::sub_439a50(&app, cpu);
        assert(cpu.esp == stack + 4 && cpu.efs == 0x555);
        assert(cpu.ebx == 0x111 && cpu.ecx == 0x222 && cpu.edx == 0x333 && cpu.ebp == 0x444);
        return std::array<uint32_t, 2>{cpu.eax, cpu.flags.eflags};
    };
    const auto prepare = [](WinApplication& app, unsigned count) {
        app.getMemory<uint32_t>(before) = witness;
        app.getMemory<uint32_t>(after) = witness;
        app.getMemory<uint32_t>(0x554f70) = first;
        for (unsigned i = 0; i < count; ++i)
            app.getMemory<uint32_t>(first + i * stride) = i + 1 < count ? first + (i + 1) * stride : 0;
        app.tableAccesses.clear();
    };
    unsigned cases = 0;
    for (const unsigned count : {65u, catalogue::capacity}) {
        for (const int index : {INT_MIN, -2, -1, 0, 48, 49, 50, 62, 63, 64, 65, 94, 95, 96, 97, INT_MAX}) {
            WinApplication app;
            prepare(app, count);
            const auto result = invoke(app, index, false);
            const bool inCache = index >= 0 && uint32_t(index) < catalogue::capacity;
            const bool present = inCache && uint32_t(index) < count;
            assert(result[0] == (present ? first + stride * uint32_t(index) : 0));
            if (inCache) {
                const uint32_t slot = catalogue::cache + 4 * uint32_t(index);
                assert((app.tableAccesses == std::vector<uint32_t>{slot, slot}));
            } else {
                assert(app.tableAccesses.empty());
                assert(std::all_of(app.memory.begin() + catalogue::cache, app.memory.begin() + after,
                                   [](uint8_t value) { return value == 0; }));
            }
            assert(app.getMemory<uint32_t>(before) == witness);
            assert(app.getMemory<uint32_t>(after) == witness);
            if (index >= 0) {
                WinApplication reference;
                prepare(reference, count);
                const auto original = invoke(reference, index, true);
                assert(result == original); // Preserve EA return value AND flags for every nonnegative case.
                assert(app.memory == reference.memory);
            }
            if (present) {
                WinApplication cachedReference = app;
                app.tableAccesses.clear();
                const auto cached = invoke(app, index, false);
                assert(cached[0] == result[0]);
                assert(cached == invoke(cachedReference, index, true));
                assert((app.tableAccesses == std::vector<uint32_t>{catalogue::cache + 4 * uint32_t(index)}));
            }
            ++cases;
        }
    }
    std::printf("PASS %u cold/cached boundary cases; negative sentinels rejected without cache access; EA ABI/flags/canaries preserved\n", cases);
}
