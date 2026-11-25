#pragma once

#include <cstdint>

namespace x86 { struct CPU; }
namespace win32 { class WinApplication; }

namespace mc1_hp {

class Tick {
public:
    Tick(win32::WinApplication*, x86::CPU&);
    ~Tick();
private:
    uint32_t tick = 0;
    uint32_t releases = 0;
    double begin = 0;
    bool recording = false;
    bool ownsVm = false;
};

class Scope {
public:
    Scope(win32::WinApplication*, x86::CPU&, uint32_t routine, bool callback = false);
    ~Scope();
private:
    win32::WinApplication* app;
    uint32_t routine;
    uint32_t car = 0;
    uint32_t releases = 0;
    double begin = 0;
    int32_t before = -1;
    int32_t identity = -1;
    uint8_t flags = 0;
    bool outer = false;
    bool ownsVm = false;
};

}
