#pragma once

#include <cstdint>

namespace win32 { class WinApplication; }

namespace web_menu_mouse {

// Scope the browser mouse to the original frontend read, including Pause.
class Poll {
public:
    Poll();
    ~Poll();
    Poll(const Poll&) = delete;
    Poll& operator=(const Poll&) = delete;
private:
    bool previous;
};

struct Event {
    uint32_t offset;
    uint32_t data;
};

unsigned read(win32::WinApplication& app, Event (&events)[2]);

}
