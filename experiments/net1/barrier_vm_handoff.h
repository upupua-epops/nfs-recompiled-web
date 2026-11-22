#pragma once

#include "../net4d3/admission.h"

namespace net1::barriers::vm {

struct Admission {
 bool owner = false;
 bool depth = false;
 bool contenders = false;
};

// The caller has verified ownership and the FS mapping. Keep the sample
// local to this poll. The underlying handoff checks depth and waiting again.
inline Admission sample(win32::WinApplication* app, const x86::CPU& cpu,
                        uint32_t expectedEntry) {
 win32::Mutex* mutex = app->getMemory<win32::Mutex*>(cpu.efs + 8);
 win32::Mutex::AdmissionSnapshot snapshot{};
 if (!mutex || !mutex->tryAdmissionSnapshot(snapshot)) return {};
 return {snapshot.ownerHost == SDL_GetCurrentThreadID() &&
             snapshot.ownerEntry == expectedEntry,
         snapshot.depth == 1, snapshot.waiting != 0};
}

// Call only after the selected policy has validated the live state, ownership,
// and the full frame range. Return to the original instruction after readmission.
// No admission data survives: the next poll must evaluate the policy again.
inline unsigned handoffPreservingFrame(win32::WinApplication* app,
                                       const x86::CPU& cpu, bool& handingOff) {
 const auto saved = cpu;
 std::array<uint32_t, 7> frame{};
 for (unsigned i = 0; i < frame.size(); ++i)
  frame[i] = app->getMemory<uint32_t>(cpu.ebp - 8 + 4 * i);

 handingOff = true;
 const auto waiting = detail::handoff(app, cpu);
 handingOff = false;

 NFS2_ASSERT(net4d3::sameArchitecturalCPU(saved, cpu));
 // Preserve the existing frame check's exception for termination.
 if (!cpu.terminate)
  for (unsigned i = 0; i < frame.size(); ++i)
   NFS2_ASSERT(frame[i] == uint32_t(app->getMemory<uint32_t>(cpu.ebp - 8 + 4 * i)));
 return waiting;
}

} // namespace net1::barriers::vm
