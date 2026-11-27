#ifdef __EMSCRIPTEN__
#include <lib/web_menu_mouse.h>

#include <array>
#include <chrono>
#include <mutex>
#include <optional>
#include <lib/winapp.h>
#include <emscripten/emscripten.h>

namespace web_menu_mouse {
namespace {

using Clock = std::chrono::steady_clock;
constexpr auto freshFor = std::chrono::milliseconds(250);
constexpr size_t maxClicks = 16;
struct Point { int x, y; Clock::time_point time; };

thread_local bool inFrontendPoll;
std::mutex mailbox;
Clock::time_point lastPoll = Clock::time_point::min();
std::optional<Point> motion, positionedClick;
std::array<Point, maxClicks> clicks;
size_t head = 0, count = 0;

}

Poll::Poll() : previous(inFrontendPoll) { inFrontendPoll = true; }
Poll::~Poll() { inFrontendPoll = previous; }

extern "C" EMSCRIPTEN_KEEPALIVE void nfs_menu_mouse(int x, int y, int action)
{
    const auto now = Clock::now();
    std::lock_guard<std::mutex> lock(mailbox);
    if (action == -1) {
        motion.reset();
        positionedClick.reset();
        head = count = 0;
        return;
    }
    if (now - freshFor > lastPoll || x < 0 || y < 0 || x > INT16_MAX || y > INT16_MAX)
        return;
    Point point{x, y, now};
    if (action == 0) {
        motion = point;
    } else if (action == 1 && count < clicks.size()) {
        clicks[(head + count) % clicks.size()] = point;
        ++count;
    }
}

unsigned read(win32::WinApplication& app, Event (&events)[2])
{
    if (!inFrontendPoll) return 0;
    const auto now = Clock::now();
    std::lock_guard<std::mutex> lock(mailbox);
    lastPoll = now;

    if (positionedClick) {
        const auto point = *positionedClick;
        positionedClick.reset();
        if (now - point.time <= freshFor) {
            // EA hit-tests before polling on each menu iteration. The previous
            // poll placed the cursor, so this release now applies to that hit.
            events[0] = {12, 0x80};
            events[1] = {12, 0};
            return 2;
        }
    }
    while (count && now - clicks[head].time > freshFor) {
        head = (head + 1) % clicks.size();
        --count;
    }
    auto point = motion;
    motion.reset();
    if (count) {
        point = positionedClick = clicks[head];
        head = (head + 1) % clicks.size();
        --count;
    }
    if (!point || now - point->time > freshFor) return 0;

    // sub_435310 accumulates relative DirectInput offsets in these two
    // coordinates and clamps them to the same client bounds as the native mouse.
    const uint32_t x = app.getMemory<uint32_t>(0x5f38f0);
    const uint32_t y = app.getMemory<uint32_t>(0x5f38f4);
    events[0] = {0, uint32_t(point->x) - x};
    events[1] = {4, uint32_t(point->y) - y};
    return 2;
}

}
#endif
