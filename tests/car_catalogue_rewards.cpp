#include <lib/car_catalogue.h>
#include <cassert>
#include <filesystem>

int main()
{
    namespace catalogue = car_catalogue;
    assert(std::filesystem::create_directories("/game/fedata/save"));

    win32::WinApplication app;
    constexpr uint32_t runner = 0x6647b0 + 0x9ac;
    const auto field = [&app](uint32_t address) -> uint32_t& {
        return app.getMemory<uint32_t>(address);
    };

    // The same model number is interpreted by its native role. The
    // assigner 473a70 sets bit 4 before publishing a stock traffic model.
    constexpr uint32_t config = 0x6fd52c;
    field(config + 0x14) = 50;
    field(config + 0x18) = 1;
    app.getMemory<uint16_t>(catalogue::driverLabels + 50 * 2) = catalogue::labelBase + 50;
    field(0x55cfb0 + 50 * 4) = 0x53b0ec;
    assert(catalogue::extendedRaceModel(&app, config));
    assert(!catalogue::stockTrafficDirectory(&app, config));
    field(config + 0x18) = 4;
    assert(!catalogue::extendedRaceModel(&app, config));
    assert(catalogue::stockTrafficDirectory(&app, config) == 0x53b0ec);
    field(config + 0x14) = catalogue::capacity;
    assert(!catalogue::stockTrafficDirectory(&app, config));
    field(config + 0x18) = 1;
    assert(!catalogue::extendedRaceModel(&app, config));

    catalogue::installed = {
        {"a001", "win:0:0:0:0"},
        {"a002", "win:1:0:0:0"},
        {"a003", "win:2:0:0:0"},
        {"a010", "ea:2"},
    };

    app.getMemory<uint16_t>(0x5595d8) = 1;
    field(0x677d30) = 2;
    field(0x6fd4b4) = 2;
    field(runner + 0x2c4) = 3;
    field(runner + 0x228) = 17280;

    // An incomplete lap, a non-local first place, a native Quit and IPX
    // must leave the optional profile unchanged.
    catalogue::recordSingleWin(&app);
    field(runner + 0x234) = 2;
    field(runner + 0x1f0) = 1;
    catalogue::recordSingleWin(&app);
    field(runner + 0x1f0) = 0;
    field(0x7d36b4) = 2;
    catalogue::recordSingleWin(&app);
    field(0x7d36b4) = 0;
    field(0x7a22e0) = 3;
    catalogue::recordSingleWin(&app);
    assert(catalogue::unlocked.empty());
    assert(!std::filesystem::exists(catalogue::progressPath));

    field(0x7a22e0) = 0;
    catalogue::recordSingleWin(&app);
    assert(catalogue::unlocked == std::set<std::string>{"a001"});
    field(0x6fd4ac) = 1;
    catalogue::recordSingleWin(&app);
    assert((catalogue::unlocked == std::set<std::string>{"a001", "a002"}));
    assert(!field(catalogue::nativeRewards));

    auto* profile = std::fopen(catalogue::progressPath, "rb");
    assert(profile);
    std::set<std::string> reloaded;
    assert(catalogue::readProgress(profile, reloaded));
    assert(std::fclose(profile) == 0);
    assert(reloaded == catalogue::unlocked);
}
