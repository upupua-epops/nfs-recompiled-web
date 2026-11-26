#pragma once

#include "ipx17d_traffic_layout.h"

#include <array>
#include <cstdint>
#include <cstdio>
#include <cstdlib>

namespace pursuit_audio {
constexpr unsigned racerCount = 16;
// 40a010 traverses every registered vehicle before selecting speech candidates.
constexpr unsigned vehicleCount = ipx17d::capacity;
#ifdef NFS_PURSUIT_AUDIO_HOST
constexpr unsigned bankCount = 13 + racerCount;
#else
constexpr unsigned bankCount = 14 + racerCount;
#endif
constexpr unsigned bankStride = 12;
constexpr unsigned firstSpeech = 15;
constexpr unsigned endSpeech = firstSpeech + racerCount;
constexpr unsigned legacyCleanupCount = 23;
constexpr unsigned cleanupCount = legacyCleanupCount + racerCount;

// A separate mapped section directly after the existing vehicle arena.
constexpr uint32_t sectionBase = ipx17d::arenaBase + ipx17d::arenaSize;
constexpr uint32_t sectionSize = 0x1000;
constexpr uint32_t banks = sectionBase;
constexpr uint32_t speech = banks + bankCount * bankStride;
constexpr uint32_t byVehicle = speech + racerCount * bankStride;
constexpr uint32_t legacySpeech = 0x571124;
constexpr uint32_t bufferField = 8;
static_assert(byVehicle + vehicleCount * 4 <= sectionBase + sectionSize);
static_assert(vehicleCount <= ipx17d::capacity && bankCount <= 0x80);

[[noreturn]] inline void reject(const char* table, unsigned value, unsigned limit)
{
    std::fprintf(stderr, "[pursuit-audio-capacity] table=%s value=%u limit=%u\n", table, value, limit);
    std::abort();
}

inline void requireVehicleCount(unsigned total)
{
    if (total > vehicleCount) reject("vehicles", total, vehicleCount);
}

inline unsigned vehicleRow(unsigned row)
{
    if (row >= vehicleCount) reject("vehicle-row", row, vehicleCount);
    return row;
}

struct VehicleScratch {
    struct Entry { uint32_t row, model; };
    std::array<Entry, vehicleCount> entries{};

    Entry& at(unsigned bytes)
    {
        if (bytes % 4) reject("vehicle-offset", bytes, vehicleCount * 4);
        return entries[vehicleRow(bytes / 4)];
    }
};

inline bool validHandle(unsigned handle)
{
    return handle < bankCount;
}

inline void requireSpeech(unsigned index)
{
    if (index < firstSpeech || index >= endSpeech) reject("speech-index", index, endSpeech);
}

inline uint32_t speechRecord(unsigned index)
{
    requireSpeech(index);
    return speech + (index - firstSpeech) * bankStride;
}

inline uint32_t speechRecordAtOffset(unsigned bytes)
{
    if (bytes % bankStride) reject("speech-offset", bytes, endSpeech * bankStride);
    return speechRecord(bytes / bankStride);
}

inline uint32_t speechHandleAddress(unsigned index)
{
    if (index < firstSpeech) return legacySpeech + index * bankStride;
    return speechRecord(index);
}

inline uint32_t cleanupBufferAddress(unsigned bytes)
{
    if (bytes % bankStride || bytes / bankStride >= cleanupCount)
        reject("cleanup-offset", bytes, cleanupCount * bankStride);
    if (bytes / bankStride < legacyCleanupCount) return legacySpeech + bytes + bufferField;
    return speech + bytes - legacyCleanupCount * bankStride + bufferField;
}

template <typename App>
inline bool isRacerBank(App* app, unsigned handle)
{
    if (!validHandle(handle)) return false;
    for (unsigned row = 0; row < racerCount; ++row) {
        const auto record = speech + row * bankStride;
        if (app->template getMemory<uint32_t>(record + bufferField) != 0 &&
            app->template getMemory<uint32_t>(record) == handle)
            return true;
    }
    return false;
}

template <typename App>
inline void clearSpeech(App* app)
{
    // Entry buffers have already been freed by 410ad0.
    for (unsigned row = 0; row < racerCount; ++row)
        app->template getMemory<uint32_t>(speech + row * bankStride) = 0;
    for (unsigned row = 0; row < vehicleCount; ++row)
        app->template getMemory<uint32_t>(byVehicle + row * 4) = 0;
}
}
