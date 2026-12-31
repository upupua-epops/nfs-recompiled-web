#pragma once
#include "conversion_local_audio.h"

namespace conversion_speech_queue {

// This voice queue delivers a level in EDX before EA applies its mixer
// sliders. Keep levels in range at this dispatch, including banks outside
// the existing racer-specific check. Valid levels and other modes still
// follow the original audio path.
inline void boundLevel(win32::WinApplication& app, x86::CPU& cpu) {
    using namespace conversion_asset_trial;
    if (!roomConversionGrid || !raceRules.generation()) return;
    const auto input=int32_t(cpu.edx);
    if (input>=0 && input<=127) return;
    const int level=input<0 ? 0 : 127;
    cpu.edx=static_cast<uint32_t>(level);
    NFS_DIAGNOSTIC(
        static thread_local unsigned reports=0;
        if (reports++<12) std::fprintf(stderr,"[conversion-voice-queue-level] tick=%u input=%d level=%d\n",
            read(app,raceTick),input,level)
    );
}
} // namespace conversion_speech_queue
