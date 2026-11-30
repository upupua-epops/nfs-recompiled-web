#pragma once

namespace ipx17a {
// Bounded standalone probes stop after their observation window. Managed rooms
// close through EA's existing end/vacancy path, not through this diagnostic stop.
inline bool activeWorldObservationExpired(double elapsedMs, bool wideOrLastQuit,
                                          bool managedVacancyExit) {
    return !managedVacancyExit && elapsedMs >= (wideOrLastQuit ? 85000 : 22000);
}
}
