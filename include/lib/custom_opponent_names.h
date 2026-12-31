#pragma once

#include <lib/custom_event.h>
#include "../../experiments/netipx1/ipx17d_traffic_layout.h"

namespace custom_opponents {

inline constexpr unsigned nativeNames = 7;
inline constexpr std::array<std::string_view, 8> names{
    "PikerMan", "Fast&Tralla", "Llizo&Furious", "Duerel",
    "Garach", "Pinturrial", "Titef", "Carre"};
inline constexpr uint32_t nameOffset = 0x34;
inline constexpr uint32_t nameCapacity = 11;
inline constexpr uint8_t aliasPrefix = 0x1f; // Never a character in an entered player name.

inline void nameRival(win32::WinApplication& app, uint32_t row)
{
    const auto topology = app.getMemory<uint32_t>(0x6fd3b0);
    if (!((topology <= 1 && custom_event::configuring() && custom_event::Menu::active->racing) ||
          (topology == 4 && app.getMemory<uint32_t>(0x7a22e0) == 3)))
        return;
    constexpr auto base = ipx17d::liveConfig;
    constexpr auto stride = ipx17d::configStride;
    if (row < base || (row - base) % stride || (row - base) / stride >= 16 ||
        !win32::MemMap::containsRange(base, row - base + stride))
        return;
    unsigned opponents = 0;
    for (auto previous = base; previous < row; previous += stride)
        opponents += app.getMemory<uint32_t>(previous + 0x18) == 2;
    if (opponents < nativeNames || opponents >= nativeNames + names.size())
        return;
    auto* field = &app.getMemory<char>(row + nameOffset);
    std::memset(field, 0, nameCapacity);
    field[0] = char(aliasPrefix);
    field[1] = 'A' + (opponents - nativeNames);
}

inline int aliasIndex(win32::WinApplication& app, uint32_t text)
{
    if (!text || !win32::MemMap::containsRange(text, 3) ||
        app.getMemory<uint8_t>(text) != aliasPrefix || app.getMemory<uint8_t>(text + 2))
        return -1;
    const int index = int(app.getMemory<uint8_t>(text + 1)) - 'A';
    return index >= 0 && unsigned(index) < names.size() ? index : -1;
}

inline const char* label(const char* name)
{
    if (uint8_t(name[0]) != aliasPrefix || name[2]) return name;
    const auto index = unsigned(int(name[1]) - 'A');
    return index < names.size() ? names[index].data() : name;
}

class DisplayNames final : public win32::GenericResource {
public:
    static inline DisplayNames* active = nullptr;
    static constexpr unsigned stride = 16;

    explicit DisplayNames(win32::WinApplication& app) : storage(stride * names.size()) {
        for (unsigned i = 0; i < names.size(); ++i)
            std::memcpy(&app.getMemory<char>(address(i)), names[i].data(), names[i].size() + 1);
        active = this;
    }
    ~DisplayNames() override { active = nullptr; }
    uint32_t address(unsigned index) const { return storage.getBlockStart() + index * stride; }

private:
    win32::MemMap storage;
};

inline uint32_t expand(win32::WinApplication& app, uint32_t text)
{
    const int index = aliasIndex(app, text);
    if (index < 0) return text;
    if (!DisplayNames::active) app.allocateResource(new DisplayNames(app));
    return DisplayNames::active->address(unsigned(index));
}

} // namespace custom_opponents
