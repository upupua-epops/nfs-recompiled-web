#pragma once

#include "pursuit_audio.h"

namespace pursuit_timing {
constexpr unsigned originalRows = 8;
constexpr unsigned rows = pursuit_audio::racerCount;
constexpr unsigned addedRows = rows - originalRows;
constexpr uint32_t extraStatus = pursuit_audio::byVehicle + pursuit_audio::vehicleCount * 4;
constexpr uint32_t extraStamp = extraStatus + addedRows;
constexpr uint32_t extraElapsed = extraStamp + addedRows * 4;
constexpr uint32_t end = extraElapsed + addedRows * 4;
static_assert(extraStamp % 4 == 0 && end <= pursuit_audio::sectionBase + pursuit_audio::sectionSize);

inline uint32_t status(unsigned row)
{
    if (row >= rows) pursuit_audio::reject("pursuit-voice-row", row, rows);
    return row < originalRows ? 0x5710c8 + row : extraStatus + row - originalRows;
}

inline uint32_t dwordAddress(unsigned offset, uint32_t original, uint32_t extra)
{
    if (offset % 4 || offset / 4 >= rows)
        pursuit_audio::reject("pursuit-voice-offset", offset, rows * 4);
    return offset < originalRows * 4 ? original + offset : extra + offset - originalRows * 4;
}

inline uint32_t stamp(unsigned offset) { return dwordAddress(offset, 0x5710d0, extraStamp); }
inline uint32_t elapsed(unsigned offset) { return dwordAddress(offset, 0x5710f0, extraElapsed); }

template<class App>
void initializeExtraRows(App* app)
{
    for (unsigned row = originalRows; row < rows; ++row) {
        app->template getMemory<uint8_t>(status(row)) = 0;
        app->template getMemory<uint32_t>(stamp(row * 4)) = 0x200;
        app->template getMemory<uint32_t>(elapsed(row * 4)) = 0;
    }
}
}
