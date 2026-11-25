#pragma once
#include <cstdint>
namespace x86 { struct CPU; }
namespace win32 { class WinApplication; }

namespace mc1_wire {

class InputScope {
public:
    InputScope(win32::WinApplication*, x86::CPU&);
    ~InputScope();
private:
    bool enabled = false;
};

class PeerScope {
public:
    explicit PeerScope(uint32_t);
    ~PeerScope();
private:
    bool enabled;
    uint32_t peer;
};

class SiteScope {
public:
    explicit SiteScope(uint32_t);
    ~SiteScope();
private:
    uint32_t previous;
};

enum class Work { timerPulse, timerSignal, worldStep, remoteCommand, remoteCredit };
void work(Work, uint32_t value = 0);
void creditGate(bool blocked, uint32_t cursor, uint32_t credit);
void credit(uint32_t);

}
