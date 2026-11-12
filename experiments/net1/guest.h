#pragma once
#include <lib/winapp.h>
#include "barrier_admission.h"
namespace net1 {
#ifdef NFS_NET3_AUTOMATIC_ROLE
void nativeRoleCheckpoint(win32::WinApplication*, x86::CPU&, uint32_t);
#endif
void install(win32::WinApplication&);
void addressCheckpoint(win32::WinApplication*, const x86::CPU&, uint32_t);
void joinCheckpoint(win32::WinApplication*, const x86::CPU&, uint32_t);
void receiveCheckpoint(win32::WinApplication*, const x86::CPU&, uint32_t);
const char* receiveSnapshot(); // Main runtime only; try-lock transport, never acquire VM.
void joinAdmission(win32::WinApplication*, const x86::CPU&); // NET-1 native join poll only.
void lobbyCheckpoint(win32::WinApplication*, const x86::CPU&, uint32_t); // Passive NET-2A profile only.
const char* lobbySnapshot(); // Browser-runtime cached history; never enters guest/VM.
void transitionCheckpoint(win32::WinApplication*, const x86::CPU&, uint32_t);
void phase1Admission(win32::WinApplication*, const x86::CPU&, uint32_t); // NET-2C confirmed pending PCs only.
void hostAck15Admission(win32::WinApplication*, const x86::CPU&, uint32_t); // NET-2E host pending ACK 15 only.
}
