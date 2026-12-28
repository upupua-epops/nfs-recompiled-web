#pragma once

#include <optional>
#include <random>

#include "conversion_asset_trial.h"

namespace conversion_asset_trial {

inline std::optional<unsigned> catalogueGrade(WinApplication& app, const x86::CPU& owner,
                                              Native catalogueRecord, uint32_t model, bool police) {
    if (model >= car_catalogue::capacity) return std::nullopt;
    const auto record = uint32_t(call(app, owner, catalogueRecord, model).eax);
    if (!record || !MemMap::containsRange(record, 0x38c) ||
        bool(read(app, record + 0x380) & 0x10) != police) return std::nullopt;
    const auto grade = read(app, record + 0x388);
    return grade < 3 ? std::optional<unsigned>(grade) : std::nullopt;
}

inline std::optional<PoliceAssignments> drawPolice(WinApplication& app, const x86::CPU& owner,
                                                   const PoliceAssignments& entrants, unsigned count,
                                                   Native catalogueCount, Native catalogueRecord,
                                                   Native openViv, Native readPhysics, Native closeViv) {
    if (!count || count > entrants.size() || !app.executionContextHeld(owner) ||
        read(app, vivHandle) || (read(app, 0x6fd4fc) & 2)) return std::nullopt;

    std::unique_ptr<MemMap> scratch(MemMap::tryAllocate(reserveBytes));
    if (!scratch) return std::nullopt;
    const auto base = scratch->getBlockStart();
    const auto descriptor = base + configOffset;
    std::memset(&app.getMemory<uint8_t>(base), 0, configOffset + ipx17d::configStride);
    app.getMemory<uint32_t>(base + 0x220) = descriptor;
    app.getMemory<uint32_t>(base + 0x528) = base + workspaceOffset;
    const auto seed = read(app, rng);
    const auto matchesCarp = [&](uint32_t model, unsigned grade, bool police) {
        app.getMemory<uint32_t>(descriptor + 0x14) = model;
        app.getMemory<uint32_t>(descriptor + 0x18) = police ? 9 : 1;
        call(app, owner, openViv, descriptor);
        if (!read(app, vivHandle)) return false;
        app.getMemory<uint32_t>(base + workspaceOffset) = UINT32_MAX;
        readCatalogueCarp(app, owner, readPhysics, base);
        const auto actual = read(app, base + workspaceOffset);
        call(app, owner, closeViv);
        NFS2_ASSERT(seed == read(app, rng) && !read(app, vivHandle));
        return actual == grade;
    };

    auto candidates = interceptorsByClass(app, owner, catalogueCount, catalogueRecord);
    std::array<bool, 3> checkedGrade{};
    std::array<bool, car_catalogue::capacity> checkedCivilian{};
    std::array<unsigned, car_catalogue::capacity> uses{};
    std::random_device entropy;
    std::mt19937 random(entropy());
    auto assignments = entrants;
    for (unsigned slot = 0; slot < count; ++slot) {
        auto& pair = assignments[slot];
        const auto grade = catalogueGrade(app, owner, catalogueRecord, pair.civilian, false);
        if (!grade || (!checkedCivilian[pair.civilian] && !matchesCarp(pair.civilian, *grade, false)))
            return std::nullopt;
        checkedCivilian[pair.civilian] = true;
        auto& pool = candidates[*grade];
        if (!checkedGrade[*grade]) {
            pool.erase(std::remove_if(pool.begin(), pool.end(), [&](auto model) {
                const bool compatible = matchesCarp(model, *grade, true);
                NFS_DIAGNOSTIC(std::fprintf(stderr, "[conversion-candidate] model=%u class=%u compatible=%u\n",
                             model, *grade, unsigned(compatible)));
                return !compatible;
            }), pool.end());
            checkedGrade[*grade] = true;
        }
        if (pool.empty()) return std::nullopt;
        const auto leastUsed = *std::min_element(pool.begin(), pool.end(), [&](auto a, auto b) {
            return uses[a] < uses[b];
        });
        std::vector<uint32_t> tied;
        for (const auto model : pool)
            if (uses[model] == uses[leastUsed]) tied.push_back(model);
        pair.interceptor = tied[std::uniform_int_distribution<std::size_t>(0, tied.size() - 1)(random)];
        ++uses[pair.interceptor];
    }
    return assignments;
}

} // namespace conversion_asset_trial
