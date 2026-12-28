#pragma once

#include "conversion_asset_trial.h"
#include "../netipx1/pursuit_audio.h"

namespace conversion_asset_trial {

struct EngineBank {
    uint32_t handle = UINT32_MAX;
    uint32_t buffer = 0;
};
inline EngineBank alternateEngineBank;
inline bool loadingAlternateEngineBank = false;
inline bool alternateEnginePlaying = false;

inline void boundConversionSpeechLevel(WinApplication& app, x86::CPU& cpu) {
    const auto value = int32_t(cpu.edx);
    if ((value >= 0 && value <= 127) || !raceRules.generation()) return;
    const auto bank = read(app, uint32_t(cpu.ebp) - 4);
    if (!pursuit_audio::isRacerBank(&app, bank)) return;
    // Keep EA's speech slider and native mixing. The volume must fit
    // before the final signed-byte store in 41844d.
    const auto level = value < 0 ? 0 : 127;
    cpu.edx = uint32_t(level);
    NFS_DIAGNOSTIC(std::fprintf(stderr, "[conversion-voice-level] tick=%u bank=%u input=%d level=%d\n",
        read(app, raceTick), bank, value, level));
}

#if NFS_CONVERSION_ROOM && NFS_DIAGNOSTICS
inline void observeConversionVoice(WinApplication& app, const x86::CPU& cpu) {
    if (!roomConversionGrid || !convertedCount) return;
    static unsigned remaining = 160;
    if (!remaining) return;
    --remaining;
    const auto bank = unsigned(cpu.edi);
    const auto bankData = pursuit_audio::validHandle(bank) ?
        read(app, pursuit_audio::banks + bank * pursuit_audio::bankStride) : 0;
    std::fprintf(stderr, "[conversion-voice] generation=%u tick=%u bank=%u sample=%u loaded=%u "
                 "audioLevel=%u destination=%08x\n", raceRules.generation(), read(app, raceTick), bank,
                 unsigned(cpu.esi), unsigned(bankData != 0), unsigned(cpu.edx), unsigned(cpu.eax));
}
#endif

inline bool keepAlternateEngineBank(uint32_t handle, uint32_t buffer) {
    if (!loadingAlternateEngineBank) return false;
    alternateEngineBank = {handle, buffer};
    return true;
}

inline const Trial* localEngineTrial(WinApplication& app) {
    if (roomConversionGrid) {
        const auto local = read(app, 0x6fd4f4);
        return app.getMemory<uint16_t>(0x7a2278) && local < trials.size() ? &trials[local] : nullptr;
    }
    const bool active = localConversionGrid || (NFS_DIAGNOSTICS && conversionEnabled.load(std::memory_order_relaxed));
    return active && !read(app, 0x6fd3b0) ? &trials[0] : nullptr;
}

inline void prepareEngineBank(WinApplication& app, const x86::CPU& owner, Native vehicleDirectory,
                              Native loadBank) {
    const auto* player = localEngineTrial(app);
    if (!player || !player->storage || alternateEngineBank.buffer ||
        !read(app, 0x55290c) || !app.executionContextHeld(owner)) return;
    const auto original = read(app, 0x571124);
    if (!pursuit_audio::validHandle(original) || !read(app, 0x57112c)) return;
    bool bankAvailable = false;
    for (unsigned bank = 0; bank < pursuit_audio::bankCount; ++bank) {
        if (!read(app, pursuit_audio::banks + bank * pursuit_audio::bankStride)) {
            bankAvailable = true;
            break;
        }
    }
    if (!bankAvailable) return;
    const auto directory = uint32_t(call(app, owner, vehicleDirectory, player->interceptor).eax);
    if (!directory || !MemMap::containsRange(directory, 5)) return;
    char path[48];
    const int length = std::snprintf(path, sizeof(path), ".\\gamedata\\carmodel\\%.4s\\car.viv",
                                     &app.getMemory<char>(directory));
    if (length <= 0 || size_t(length) >= sizeof(path)) return;
    std::unique_ptr<MemMap> scratch(MemMap::tryAllocate(sizeof(path)));
    if (!scratch) return;
    const auto guestPath = scratch->getBlockStart();
    std::memcpy(&app.getMemory<char>(guestPath), path, length + 1);
    const auto seed = read(app, rng);
    const auto originalBuffer = read(app, 0x57112c);
    loadingAlternateEngineBank = true;
    call(app, owner, loadBank, guestPath, 0);
    loadingAlternateEngineBank = false;
    NFS2_ASSERT(read(app, 0x571124) == original && read(app, 0x57112c) == originalBuffer && read(app, rng) == seed);
    if (!alternateEngineBank.buffer) return;
    NFS2_ASSERT(pursuit_audio::validHandle(alternateEngineBank.handle) &&
                alternateEngineBank.handle != original && alternateEngineBank.buffer != originalBuffer &&
                allocated(app, alternateEngineBank.buffer));
    NFS_DIAGNOSTIC(std::fprintf(stderr, "[conversion-audio] reserved model=%u bank=%u original=%u rngSame=1\n",
                 player->interceptor, alternateEngineBank.handle, original));
}

inline void updateEngineBank(WinApplication& app, const x86::CPU& owner, Native stopVoice, Native playVoice) {
    const auto* player = localEngineTrial(app);
    if (!player || !alternateEngineBank.buffer || !read(app, 0x55290c) || !app.executionContextHeld(owner)) return;
    const bool converted = player->original.shape != 0;
    if (converted == alternateEnginePlaying) return;
    constexpr std::array channels{0x570de8u, 0x570df8u};
    const auto bank = converted ? alternateEngineBank.handle : read(app, 0x571124);
    if (!pursuit_audio::validHandle(bank)) return;
    const auto seed = read(app, rng);
    std::array<uint32_t, channels.size()> previous{};
    std::array<uint32_t, channels.size()> started{};
    for (std::size_t i = 0; i < channels.size(); ++i) {
        previous[i] = read(app, channels[i]);
        if (previous[i] == UINT32_MAX) return;
    }
    // The two primary engine loops use samples 0 and 1. 414830 starts
    // both at zero volume and centered pan for the primary player. EA's normal
    // RPM update continues to control the same two channels.
    auto mixer = owner;
    mixer.ecx = 0;
    for (unsigned i = 0; i < channels.size(); ++i) {
        started[i] = call(app, mixer, playVoice, bank, i, 0, {0x40}).eax;
        if (started[i] == UINT32_MAX) {
            for (unsigned j = 0; j < i; ++j) call(app, owner, stopVoice, started[j]);
            return;
        }
    }
    for (std::size_t i = 0; i < channels.size(); ++i) {
        if (started[i] != previous[i]) call(app, owner, stopVoice, previous[i]);
        app.getMemory<uint32_t>(channels[i]) = started[i];
    }
    alternateEnginePlaying = converted;
    NFS2_ASSERT(read(app, rng) == seed);
    NFS_DIAGNOSTIC(std::fprintf(stderr, "[conversion-audio] bound bank=%u converted=%u rngSame=1 voices=%08x,%08x\n",
                 bank, unsigned(converted), started[0], started[1]));
}

inline void releaseEngineBank(WinApplication& app, const x86::CPU& owner, Native freeBuffer) {
    if (!alternateEngineBank.buffer) return;
    const auto buffer = alternateEngineBank.buffer;
    const auto bank = alternateEngineBank.handle;
    // This runs after EA has stopped voices and unpublished every handle.
    NFS2_ASSERT(!read(app, pursuit_audio::banks + bank * pursuit_audio::bankStride) &&
                app.executionContextHeld(owner) && allocated(app, buffer));
    const auto pool = poolFor(app, buffer);
    const auto seed = read(app, rng);
    call(app, owner, freeBuffer, buffer);
    const bool released = freeBlockCovering(app, pool, buffer - 16) != 0;
    NFS2_ASSERT(released && read(app, rng) == seed);
    alternateEngineBank = {};
    alternateEnginePlaying = false;
    NFS_DIAGNOSTIC(std::fprintf(stderr, "[conversion-audio] released bank=%u rngSame=1\n", bank));
}

} // namespace conversion_asset_trial
