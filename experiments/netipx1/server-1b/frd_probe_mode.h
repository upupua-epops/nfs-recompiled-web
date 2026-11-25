#pragma once

namespace frdprobe {
// Set before starting the SDL worker. The native race runs the real loaders.
// The offline component's JavaScript receives only its own fixed fixtures.
inline bool liveNativeRace = false;
}
