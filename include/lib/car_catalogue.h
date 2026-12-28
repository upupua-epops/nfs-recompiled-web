#pragma once

#include <lib/frontend_text_ids.h>

#include <lib/winapp.h>
#ifdef NFS_ADDON_CAREER
#include <lib/addon_career.h>
#endif

#include <array>
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <map>
#include <set>
#include <string>

#ifdef __EMSCRIPTEN__
#include <emscripten/threading.h>
#endif
#ifdef NFS_NETIPX17D_TRAFFIC_STORAGE
#include "ipx17d_traffic_layout.h"
#endif

namespace car_catalogue {

inline constexpr uint32_t capacity = frontend_text_ids::carCapacity;
// Native 0x7bd+50 falls into other frontend string IDs.
inline constexpr uint32_t labelBase = frontend_text_ids::carBase;
inline constexpr uint32_t sectionBase = 0xb80000;
inline constexpr uint32_t sectionSize = 0x2000;
inline constexpr uint32_t cache = sectionBase;
inline constexpr uint32_t driverLabels = sectionBase + 0x204;
inline constexpr uint32_t driverAllowed = sectionBase + 0x300;
inline constexpr uint32_t driverColours = sectionBase + 0x400;
inline constexpr uint32_t opponentLabels = sectionBase + 0x600;
inline constexpr uint32_t opponentAllowed = sectionBase + 0x700;
inline constexpr uint32_t opponentColours = sectionBase + 0x800;
inline constexpr uint32_t categories = sectionBase + 0xa00;
inline constexpr uint32_t categoryStride = capacity * sizeof(uint32_t);
static_assert(categories + categoryStride * 4 <= sectionBase + sectionSize);

inline constexpr char progressPath[] = "/game/fedata/save/addon-unlocks.txt";
inline constexpr char pendingPath[] = "/game/fedata/save/addon-unlocks.tmp";
inline constexpr char progressHeader[] = "NFS3-ADDON-1\n";
inline constexpr char guidPrefix[] = "NFS3WEBADDON";
inline constexpr size_t maxUnlocked = 4096;
inline constexpr uint32_t nativeRewards = 0x6fd2a8;

inline std::map<std::string, std::string> installed;
inline std::set<std::string> unlocked;
inline bool initialized = false;
inline bool progressReadable = true;

inline bool validId(const std::string& id)
{
    return id.size() == 4 && id.find_first_not_of("0123456789abcdefghijklmnopqrstuvwxyz") == std::string::npos;
}

inline std::string fromGuid(win32::WinApplication* app, uint32_t guid)
{
    if (!win32::MemMap::containsRange(guid, 16))
        return {};
    for (unsigned i = 0; i < sizeof(guidPrefix) - 1; ++i)
        if (app->getMemory<char>(guid + i) != guidPrefix[i])
            return {};
    std::string id;
    for (unsigned i = 12; i < 16; ++i)
        id += app->getMemory<char>(guid + i);
    return validId(id) ? id : std::string{};
}

// The native loading routine builds its path in a 256-byte stack buffer.
// Its GUID copy follows the buffer. Only the filename appended by sprintf
// changes; EA still checks existence and picks the map under its own rules.
inline void loadingSlide(win32::WinApplication* app, uint32_t buffer, uint32_t filename)
{
    const std::string id = fromGuid(app, buffer + 0x100);
    if (id.empty())
        return;
    const std::string name = "addon-" + id + ".qfs";
    const size_t bytes = name.size() + 1;
    if (filename < buffer || filename - buffer > 0x100 - bytes ||
        !win32::MemMap::containsRange(filename, bytes))
        return;
    for (size_t i = 0; i < bytes; ++i)
        app->getMemory<char>(filename + i) = name.c_str()[i];
}

inline bool onlineMenu(win32::WinApplication* app)
{
    const auto mode = app->getMemory<uint32_t>(0x6fd3b0);
    return mode >= 2 && mode <= 4 && app->getMemory<uint32_t>(0x55e71c) == 1 &&
        app->getMemory<uint32_t>(0x7a22e0) == 3 && app->getMemory<uint32_t>(0x7a22e4) == 1;
}

inline bool allowed(win32::WinApplication* app, const std::string& id)
{
    if (!installed.count(id))
        return false;
    if (onlineMenu(app))
        return true;
#ifdef NFS_ADDON_CAREER
    return addon_career::grants.count(id);
#else
    return unlocked.count(id);
#endif
}

inline bool readProgress(std::FILE* file, std::set<std::string>& result)
{
    char line[sizeof(progressHeader)];
    if (!std::fgets(line, sizeof(line), file) || std::string(line) != progressHeader)
        return false;
    while (std::fgets(line, sizeof(line), file)) {
        const std::string entry(line);
        if (entry.size() != 5 || entry.back() != '\n' || !validId(entry.substr(0, 4)) ||
            result.size() == maxUnlocked || !result.insert(entry.substr(0, 4)).second)
            return false;
    }
    return !std::ferror(file);
}

inline bool saveProgress(const std::set<std::string>& next)
{
    if (!progressReadable || next.size() > maxUnlocked)
        return false;
    auto* file = std::fopen(pendingPath, "wb");
    if (!file)
        return false;
    bool ok = std::fputs(progressHeader, file) >= 0;
    for (const auto& id : next)
        ok &= std::fprintf(file, "%s\n", id.c_str()) == 5;
    if (std::fclose(file) != 0)
        ok = false;
    if (ok && std::rename(pendingPath, progressPath) == 0) {
#ifdef __EMSCRIPTEN__
        MAIN_THREAD_EM_ASM({
            Module['nfsUserStorage']?.fileClosed(UTF8ToString($0), false);
        }, progressPath);
#endif
        return true;
    }
    std::remove(pendingPath);
    return false;
}

inline void award(const std::string& key)
{
    for (const auto& [id, reward] : installed) {
        if (reward != key || unlocked.count(id))
            continue;
        auto next = unlocked;
        next.insert(id);
        if (saveProgress(next)) {
            unlocked.swap(next);
            std::printf("[car-catalogue] earned %s by %s\n", id.c_str(), key.c_str());
        } else {
            std::fprintf(stderr, "[car-catalogue] could not save unlock %s\n", id.c_str());
        }
        return;
    }
}

inline void awardNative(uint32_t flags)
{
    for (uint32_t bit : {1u, 2u, 4u, 8u, 16u})
        if (flags & bit)
            award("ea:" + std::to_string(bit));
}

inline void recordSingleWin(win32::WinApplication* app)
{
    const auto word = [app](uint32_t address) { return uint32_t(app->getMemory<uint32_t>(address)); };
    if (word(0x6fd3b0) != 0 || word(0x6fd3b8) != 0 || word(0x7a22e0) == 3 ||
        word(0x7d36b4) != 0 || !word(0x677d30))
        return;
    // 44e1a0 has just sorted the retained results through 455c10.
    // The temporary lookup 455dd0 restores its previous order on return.
    const unsigned first = app->getMemory<uint16_t>(0x5595d8);
    if (first >= word(0x677d30) || first >= 16)
        return;
    const uint32_t runner = 0x6647b0 + first * 0x9ac;
    // The original crossing handler records the last lap and finish tick at
    // 4ce485 and 4ce4ac. The status alone can also be set during teardown.
    const unsigned laps = word(0x6fd4b4);
    if (word(runner + 0x1f0) != word(0x6fd4f4) || word(runner + 0x2c4) != 3 ||
        !laps || word(runner + 0x234) != laps || !word(runner + 0x228))
        return;
    const unsigned track = word(0x6fd4ac), skill = word(0x6fd470);
    const unsigned reverse = word(0x6fd4c0), mirror = word(0x6fd4c4);
    if (track >= 8 || skill > 1 || reverse > 1 || mirror > 1)
        return;
    const std::string key = "win:" + std::to_string(track) + ':' + std::to_string(skill) + ':' +
        std::to_string(reverse) + ':' + std::to_string(mirror);
    award(key);
}

inline void inheritNativeRewards(win32::WinApplication* app)
{
    if (app->getMemory<uint32_t>(0x6fd3b0) == 0 && app->getMemory<uint32_t>(0x7a22e0) != 3)
        awardNative(app->getMemory<uint32_t>(nativeRewards));
}

inline void initialize(win32::WinApplication* app)
{
    if (initialized)
        return;
    if (!win32::MemMap::containsRange(sectionBase, sectionSize))
        std::abort();
    for (uint32_t row = 0x5564b4; row <= 0x556504; row += 20) {
        if (app->getMemory<uint32_t>(row) != 0x554fa8 ||
            app->getMemory<uint32_t>(row + 4) != 0x55500a ||
            app->getMemory<uint32_t>(row + 8) != 0x55506c)
            std::abort();
        app->getMemory<uint32_t>(row) = driverLabels;
        app->getMemory<uint32_t>(row + 4) = driverAllowed;
        app->getMemory<uint32_t>(row + 8) = driverColours;
    }
    if (app->getMemory<uint32_t>(0x556518) != 0x555130 ||
        app->getMemory<uint32_t>(0x55651c) != 0x55519a ||
        app->getMemory<uint32_t>(0x556520) != 0x555204)
        std::abort();
    app->getMemory<uint32_t>(0x556518) = opponentLabels;
    app->getMemory<uint32_t>(0x55651c) = opponentAllowed;
    app->getMemory<uint32_t>(0x556520) = opponentColours;
    auto* manifest = std::fopen("/game/car-catalogue.tsv", "rb");
    if (!manifest)
        std::abort();
    char id[5], reward[32];
    while (std::fscanf(manifest, "%4s %31s", id, reward) == 2) {
        if (!validId(id) || installed.size() == capacity || !installed.emplace(id, reward).second)
            std::abort();
    }
    if (!std::feof(manifest) || std::ferror(manifest) || std::fclose(manifest) != 0 || installed.empty())
        std::abort();
    if (auto* profile = std::fopen(progressPath, "rb")) {
        std::set<std::string> snapshot;
        progressReadable = readProgress(profile, snapshot);
        std::fclose(profile);
        if (progressReadable)
            unlocked.swap(snapshot);
        else
            std::fputs("[car-catalogue] Invalid addon progress left unchanged\n", stderr);
    }
    initialized = true;
    std::printf("[car-catalogue] installed=%zu unlocked=%zu\n", installed.size(), unlocked.size());
}

inline void checkCount(unsigned count)
{
    if (count > capacity) {
        std::fprintf(stderr, "[car-catalogue] native count %u exceeds %u\n", count, capacity);
        std::abort();
    }
}

inline bool extendedCatalogueModel(win32::WinApplication* app, uint32_t model)
{
    return model >= 50 && model < capacity &&
        app->getMemory<uint16_t>(driverLabels + 2 * model) == labelBase + model;
}

// Address of an original inline configuration after the optional IPX relocation.
// Replay images elsewhere in memory retain their native addresses.
inline uint32_t configurationAddress(uint32_t address)
{
#ifdef NFS_NETIPX17D_TRAFFIC_STORAGE
    constexpr uint32_t original = 0x6fd52c;
    if (address >= original && address < original + ipx17d::capacity * ipx17d::configStride)
        return ipx17d::configRows + (address - original);
#endif
    return address;
}

// A catalogue ordinal >=50 overlaps EA's separate model IDs for traffic.
// Runtime callers supply the original 108-byte vehicle configuration.
#if NFS_CONVERSION_LOCAL_TRIAL
inline uint32_t conversionPoliceConfig = 0;
#endif
inline bool extendedRaceModel(win32::WinApplication* app, uint32_t config)
{
    if (!win32::MemMap::containsRange(config, 0x1c))
        return false;
    const unsigned model = app->getMemory<uint32_t>(config + 0x14);
    const unsigned role = app->getMemory<uint32_t>(config + 0x18);
    const bool racer = (role & 3) && !(role & 4);
#if NFS_CONVERSION_LOCAL_TRIAL
    return (racer || (role == 8 && config == conversionPoliceConfig)) && extendedCatalogueModel(app, model);
#else
    return racer && extendedCatalogueModel(app, model);
#endif
}

inline uint32_t stockTrafficDirectory(win32::WinApplication* app, uint32_t config)
{
    if (!win32::MemMap::containsRange(config, 0x1c) ||
        !(app->getMemory<uint32_t>(config + 0x18) & 4))
        return 0;
    const unsigned model = app->getMemory<uint32_t>(config + 0x14);
    if (model < 50 || model >= capacity)
        return 0;
    // 4392b0's original directory dispatch, before the catalogue cache
    // grew to overlap the 50..66 stock traffic codes.
    return app->getMemory<uint32_t>(0x55cfb0 + model * 4);
}

inline void refreshAddonColour(win32::WinApplication* app, unsigned row)
{
    if (row >= capacity)
        return;
    const uint32_t record = app->getMemory<uint32_t>(cache + 4 * row);
    if (!record || fromGuid(app, record + 0x31c).empty())
        return;
    app->getMemory<uint32_t>(driverColours + 4 * row) = 0xff649dfd;
    app->getMemory<uint32_t>(opponentColours + 16 + 4 * row) = 0xff649dfd;
}

enum class CarMenuOrder { Native, Display };

// Translate between rows in the open Player Car list and EA's catalogue.
// EA updates driverAllowed for the current class, role, mode and rewards.
inline int32_t playerCarMenuRow(win32::WinApplication* app, uint32_t list, uint32_t flags,
                               int32_t row, CarMenuOrder result)
{
    constexpr char playerList[] = "cars";
    if (row < 0 || uint32_t(row) >= capacity || flags != driverAllowed ||
        app->getMemory<uint32_t>(0x6fd3b0) != 0 ||
        !win32::MemMap::containsRange(list, sizeof(playerList)))
        return row;
    for (unsigned i = 0; i < sizeof(playerList); ++i)
        if (app->getMemory<char>(list + i) != playerList[i])
            return row;

    int32_t display = 0;
    for (bool available : {true, false}) {
        for (unsigned native = 0; native < capacity; ++native) {
            if (!app->getMemory<uint16_t>(driverLabels + 2 * native))
                break;
            if ((app->getMemory<uint16_t>(flags + 2 * native) != 0) != available)
                continue;
            if (result == CarMenuOrder::Native && display == row)
                return native;
            if (result == CarMenuOrder::Display && native == uint32_t(row))
                return display;
            ++display;
        }
    }
    return row;
}

} // namespace car_catalogue
