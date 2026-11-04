#pragma once
#include <lib/winapp.h>
namespace net1 {
void install(win32::WinApplication&);
void addressCheckpoint(win32::WinApplication*, const x86::CPU&, uint32_t);
void joinCheckpoint(win32::WinApplication*, const x86::CPU&, uint32_t);
void receiveCheckpoint(win32::WinApplication*, const x86::CPU&, uint32_t);
const char* receiveSnapshot(); // Main runtime only; try-lock transport, never acquire VM.
void joinAdmission(win32::WinApplication*, const x86::CPU&); // NET-1 native join poll only.
}
