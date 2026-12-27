#pragma once

namespace x86 { struct CPU; }

namespace frdprobe {
inline constexpr unsigned nativeLobbyReturnCapacity = 16;
inline thread_local unsigned resultsRoomPopulation = 0;
inline thread_local const x86::CPU* resultsFadeLineCpu = nullptr;
}
