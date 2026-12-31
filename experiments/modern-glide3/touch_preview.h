#include <lib/diagnostic_logging.h>
// Included once by the browser game.
#include "touch_preview_bridge.h"
#if defined(NFS_NETIPX18B_NATIVE_LOBBY) && defined(NFS_NETIPX16B)
#include "netipx1/guest.h"
#include "netipx1/ipx16b_layout.h"
#endif
#include <algorithm>
#include <array>
#include <atomic>
#include <cmath>
#include <cstddef>
#include <cstdio>
#include <cstring>
#include <emscripten/threading.h>
#include <mutex>
#include <string>

namespace glide3_touch {
namespace {
constexpr uint32_t nameText = 0x558b58;
constexpr uint32_t nameLength = 0x558b50;
constexpr uint32_t nameLimit = 0x558b54;
constexpr size_t maxName = 29;
struct NameView {
    uint32_t token = 0, kind = 0, limit = 0, length = 0;
    float field[4]{};
    int32_t buttons[8]{};
    uint8_t text[maxName]{};
};
static_assert(offsetof(NameView, text) == 64);

std::atomic<bool> frontend{false}, menuPresented{false}, introBlitted{false}, introPresented{false};
std::atomic<int> steering{0};
std::atomic<uint32_t> gamepadAxes{0};
std::array<std::atomic<uint32_t>, 13> gamepadBindings{};
std::atomic<bool> gamepadMenu{false};
std::atomic<bool> gameSetupPresented{false};
std::atomic<unsigned> roomChoiceSound{0};
constexpr uint32_t layoutUnit = 65535;
std::atomic<uint32_t> hudTop{UINT32_MAX};
int timingTop = -1;
bool conversionPoliceTiming = false;
race_timing::Rows timingRows;

int requestedHudTop(win32::WinApplication& app) {
    const auto fraction = hudTop.load(std::memory_order_relaxed);
    if (fraction == UINT32_MAX || app.getMemory<uint32_t>(0x6fd3b0) == 1) return -1;
    return int(std::ceil(float(fraction) * app.getMemory<uint32_t>(0x7cdacc) / layoutUnit));
}
std::mutex nameMutex;
NameView view;
std::array<char, 11> playerName{};
uint32_t dialog = 0, generation = 0;
std::array<float, 4> fieldRect{};
uint32_t fieldDialog = 0;
std::array<uint8_t, maxName> incoming;
struct CarListView {
    uint32_t token = 0;
    int32_t rect[4]{};
    int32_t highlighted = 0, rows = 0, first = 0;
    int32_t up[4]{}, down[4]{};
};
std::mutex carListMutex;
CarListView drawnCarList, visibleCarList;
uint32_t drawnWidget = 0, visibleWidget = 0, carListGeneration = 0;
int carListSteps = 0;
struct LobbyRosterView {
    int32_t count = 0, first = 0, x = 0, y = 0;
    struct Row {
        uint8_t slot = 255;
        std::array<uint8_t, 11> name{};
    };
    std::array<Row, 8> players{};
};
static_assert(offsetof(LobbyRosterView, players) == 16 && sizeof(LobbyRosterView::Row) == 12);
std::mutex rosterMutex;
LobbyRosterView drawnRoster, visibleRoster;
int rosterFirst = 0, rosterSteps = 0;
struct CarListFields {
    uint32_t name, highlighted, scrollRow, first, last, scrollTime;
};
constexpr CarListFields carListFields(CarList kind) {
    if (kind == CarList::Setup) return {0x60, 0x52, 0x54, 0x58, 0x5a, 0x55a424};
    return {0x64, 0x56, 0x58, 0x5c, 0x5e, 0x55a434};
}
struct Edit {
    unsigned action = 0, cursor = 0, previousKey = 0;
    std::string value;
} edit;

uint32_t nameDialog(win32::WinApplication& app) {
    if (app.getMemory<uint32_t>(0x558b14) != 3 || !app.getMemory<uint8_t>(0x558b10)) return 0;
    const uint32_t callback = app.getMemory<uint32_t>(0x558b18);
    // Native initial player name, player setup name and IPX Create name.
    switch (callback) {
        case 0x44af90: case 0x44b040: case 0x45cdd0: case 0x45ce60:
        case 0x43f640: case 0x43f680: case 0x43fa00:
            return callback;
        default: return 0;
    }
}

void changeDialog(uint32_t next) {
    if (next == dialog) return;
    dialog = next;
    ++generation;
    view = {};
    edit = {};
}

void publishCarList() {
    std::lock_guard<std::mutex> lock(carListMutex);
    if (visibleWidget != drawnWidget) {
        ++carListGeneration;
        carListSteps = 0;
    }
    visibleWidget = drawnWidget;
    visibleCarList = drawnCarList;
    visibleCarList.token = visibleWidget ? carListGeneration : 0;
    drawnWidget = 0;
    drawnCarList = {};
}

}

void frontendPoll() { frontend.store(true, std::memory_order_relaxed); }
bool takeRoomChoiceSound() {
    if (!roomChoiceSound.load(std::memory_order_relaxed)) return false;
    roomChoiceSound.fetch_sub(1, std::memory_order_relaxed);
    return true;
}

LobbyRosterLayout::LobbyRosterLayout([[maybe_unused]] win32::WinApplication& app,
                                     [[maybe_unused]] const x86::CPU& cpu,
                                     [[maybe_unused]] int x, [[maybe_unused]] int y) {
    for (unsigned row = 0; row < rows.size(); ++row) rows[row] = row;
#if defined(NFS_NETIPX18B_NATIVE_LOBBY) && defined(NFS_NETIPX16B)
    if (!netipx1::nativeRoomRosterActive(&app, cpu)) return;
    std::array<unsigned, ipx16b::playerCapacity> occupied{};
    unsigned count = 0;
    const unsigned machines = app.getMemory<uint16_t>(0x7a2276);
    auto police = 0;
    for (unsigned row = 0; row < occupied.size(); ++row) {
        const unsigned machine = app.getMemory<uint16_t>(ipx16b::slotMapStorage + 2 * row);
        const auto entry = ipx16b::readyRows + ipx16b::readyRowSize * row;
        if (machine == 0 || machine >= machines || app.getMemory<uint8_t>(entry) != 3 ||
            app.getMemory<uint32_t>(entry + 4) != row) continue;
        occupied[count++] = row;
        if (row < rows.size() && (app.getMemory<uint8_t>(entry + 80) & 0x10)) ++police;
    }
    occupiedCount = count;
    const std::lock_guard<std::mutex> lock(rosterMutex);
    rosterFirst = std::clamp(rosterFirst + rosterSteps, 0, std::max(0, int(count) - int(rows.size())));
    rosterSteps = 0;
    drawnRoster = {int32_t(count), rosterFirst, x, y};
    if (count > rows.size()) {
        for (unsigned row = 0; row < rows.size(); ++row) rows[row] = occupied[unsigned(rosterFirst) + row];
        // The unscrolled EA counter is read by the Hot Pursuit menu. Rendering
        // a different window must not change that decision.
        policeCount = police;
    }
    for (unsigned row = 0; row < rows.size(); ++row) {
        if (count <= rows.size() &&
            std::find(occupied.begin(), occupied.begin() + count, rows[row]) == occupied.begin() + count)
            continue;
        auto& player = drawnRoster.players[row];
        player.slot = rows[row];
        const auto entry = ipx16b::readyRows + ipx16b::readyRowSize * player.slot;
        std::memcpy(player.name.data(), &app.getMemory<char>(entry + 9), player.name.size());
    }
#endif
}

unsigned LobbyRosterLayout::nativeRow(unsigned row) const { return rows[row]; }

void LobbyRosterLayout::drawOccupancy([[maybe_unused]] win32::WinApplication& app,
                                     [[maybe_unused]] x86::CPU& owner,
                                     [[maybe_unused]] void (*draw)(win32::WinApplication*, x86::CPU&),
                                     [[maybe_unused]] int x, [[maybe_unused]] int y) const {
#if defined(NFS_NETIPX18B_NATIVE_LOBBY) && defined(NFS_NETIPX16B)
    if (!occupiedCount) return;
    char label[20]{};
    std::snprintf(label, sizeof(label), "Players: %u/%u", occupiedCount, unsigned(ipx16b::playerCapacity));

    // Match the native headings. EA consumes the string during this call and pops both arguments.
    auto cpu = owner;
    cpu.esp -= sizeof(label);
    const auto text = uint32_t(cpu.esp);
    std::memcpy(&app.getMemory<char>(text), label, sizeof(label));
    cpu.eax = text;
    cpu.edx = x + 2;
    cpu.ebx = y - 14;
    cpu.ecx = 0x12;
    cpu.esp -= 12;
    app.getMemory<uint32_t>(cpu.esp + 4) = 0;
    app.getMemory<uint32_t>(cpu.esp + 8) = 0xff649dfd;
    draw(&app, cpu);
    owner.terminate = cpu.terminate;
#endif
}

void LobbyRosterLayout::preservePoliceCount(win32::WinApplication& app) const {
    if (policeCount >= 0) app.getMemory<uint32_t>(0x55e5d0) = unsigned(policeCount);
}
void introFrame() { introBlitted.store(true, std::memory_order_relaxed); }
void introPublication() {
    if (introBlitted.load(std::memory_order_relaxed) && !menuPresented.load(std::memory_order_relaxed) &&
        !introPresented.exchange(true, std::memory_order_relaxed))
        std::fputs("[touch-intro] EA movie published through front LFB\n", stderr);
}

void nameField(win32::WinApplication& app, int x, int y, int width, int height) {
    fieldDialog = nameDialog(app);
    fieldRect = {float(x), float(y), float(x + width), float(y + height)};
}

void carListDraw(win32::WinApplication& app, CarList kind, uint32_t widget,
                 int x, int y, int width, int height) {
    const auto fields = carListFields(kind);
    const uint32_t list = app.getMemory<uint32_t>(widget + fields.name);
    if (!win32::MemMap::containsRange(list, 5)) return;
    const auto* name = &app.getMemory<char>(list);
    // The two native renderers reach their rectangle call only for an open list.
    const bool opponent = win32::MemMap::containsRange(list, 7) &&
                          std::memcmp(name, "opcars", 7) == 0;
    const bool garage = win32::MemMap::containsRange(list, 11) &&
                        std::memcmp(name, "garagecars", 11) == 0;
    if (!opponent && !garage && std::memcmp(name, "cars", 5) != 0 && std::memcmp(name, "car2", 5) != 0) return;
    const int first = app.getMemory<int16_t>(widget + fields.first);
    const int last = app.getMemory<int16_t>(widget + fields.last);
    drawnWidget = widget;
    drawnCarList = {0, {x, y, x + width, y + height},
        app.getMemory<int16_t>(widget + fields.highlighted), last - first + 1, first};
}

void carListArrow(CarList kind, uint32_t widget, int x, int y, int step) {
    if (drawnWidget != widget) return;
    auto& arrow = step < 0 ? drawnCarList.up : drawnCarList.down;
    // EA submits these arrows at the left edge of the first/last row.
    // Extend the 16-unit tile slightly at the outside edges for a touch.
    // Its inner edge stops before the car-name text hit target.
    arrow[0] = x - 5;
    arrow[1] = y - 5;
    arrow[2] = x + 20;
    arrow[3] = y + 21;
    if (kind == CarList::Setup) {
        const auto& rect = drawnCarList.rect;
        arrow[0] = std::max(arrow[0], rect[0]);
        arrow[1] = std::max(arrow[1], rect[1]);
        arrow[2] = std::min(arrow[2], rect[2]);
        arrow[3] = std::min(arrow[3], rect[3]);
    }
}

int carListScrollRow(win32::WinApplication& app, CarList kind, uint32_t widget, int mouseRow, int count) {
    std::lock_guard<std::mutex> lock(carListMutex);
    if (widget != visibleWidget || !carListSteps) return mouseRow;
    const auto fields = carListFields(kind);
    const int first = app.getMemory<int16_t>(widget + fields.first);
    const int last = app.getMemory<int16_t>(widget + fields.last);
    const bool down = carListSteps > 0;
    if (down ? last >= count - 1 : first <= 0) {
        carListSteps = 0;
        return mouseRow;
    }
    // The native hover path accepts a row outside the list and performs its
    // own paced, clamped update. Consume one request on that same deadline.
    const int64_t elapsed = int64_t(app.getMemory<int32_t>(0x79c1a4)) - app.getMemory<int32_t>(fields.scrollTime);
    if (elapsed > 16) carListSteps += down ? -1 : 1;
    return down ? app.getMemory<int16_t>(widget + fields.scrollRow) : -1;
}

void presented(win32::WinApplication& app) {
    {
        const std::lock_guard<std::mutex> lock(rosterMutex);
        visibleRoster = drawnRoster;
        drawnRoster = {};
        if (!visibleRoster.count) rosterFirst = rosterSteps = 0;
    }
    if (!frontend.load(std::memory_order_relaxed)) return;
    menuPresented.store(true, std::memory_order_relaxed);
    {
        std::lock_guard<std::mutex> lock(nameMutex);
        if (win32::MemMap::containsRange(0x6fd2fc, playerName.size() - 1))
            std::memcpy(playerName.data(), &app.getMemory<char>(0x6fd2fc), playerName.size() - 1);
    }
    const uint32_t menu = app.getMemory<uint32_t>(0x559230);
    const uint32_t name = menu && win32::MemMap::containsRange(menu + 0x14, 4)
        ? uint32_t(app.getMemory<uint32_t>(menu + 0x14)) : 0;
    const auto named = [&](const auto& expected) {
        return name && win32::MemMap::containsRange(name, sizeof(expected)) &&
            std::memcmp(&app.getMemory<char>(name), expected, sizeof(expected)) == 0;
    };
    gamepadMenu.store(named("xboxpad"), std::memory_order_relaxed);
    const bool gameSetup = named("setup") || named("setux");
    const bool wasGameSetup = gameSetupPresented.exchange(gameSetup, std::memory_order_relaxed);
    if (gameSetup && !wasGameSetup)
        MAIN_THREAD_ASYNC_EM_ASM({ Module.updateUnifiedIpxTransport?.(false); });
    publishCarList();
    const auto next = nameDialog(app);
    if (!next && !dialog) return;
    std::lock_guard<std::mutex> lock(nameMutex);
    changeDialog(next);
    if (edit.action == 3) edit = {};
    if (!dialog || dialog != fieldDialog) return;
    view.token = generation;
    view.kind = dialog == 0x43f640 || dialog == 0x43f680 || dialog == 0x43fa00 ? 2 : 1;
    view.limit = std::min<uint32_t>(app.getMemory<uint32_t>(nameLimit), maxName);
    view.length = std::min<uint32_t>(app.getMemory<uint32_t>(nameLength), view.limit);
    std::copy(fieldRect.begin(), fieldRect.end(), view.field);
    for (unsigned i = 0; i < 2; ++i) {
        const auto rect = 0x661000 + 8*i;
        const int y = app.getMemory<int16_t>(rect), x = app.getMemory<int16_t>(rect + 2);
        view.buttons[4*i] = x;
        view.buttons[4*i + 1] = y;
        view.buttons[4*i + 2] = x + int(app.getMemory<int16_t>(rect + 4));
        view.buttons[4*i + 3] = y + int(app.getMemory<int16_t>(rect + 6));
    }
    std::memcpy(view.text, &app.getMemory<uint8_t>(nameText), view.length);
}

unsigned frontendKey(win32::WinApplication& app) {
    if (!frontend.load(std::memory_order_relaxed)) return 0;
    const auto next = nameDialog(app);
    if (!next && !dialog) return 0;
    std::lock_guard<std::mutex> lock(nameMutex);
    changeDialog(next);
    if (edit.action == 2) {
        edit.action = 3;
        return 27;
    }
    if (edit.action != 1) return 0;
    const bool erasing = edit.cursor == 0 && app.getMemory<uint32_t>(nameLength);
    const unsigned key = erasing ? 8 : edit.cursor < edit.value.size() ? uint8_t(edit.value[edit.cursor]) : 13;
    // A repeated physical key can return to idle between presses. Preserve
    // that boundary in the frontend poll rather than sending a repeated level.
    if (edit.previousKey == key) {
        edit.previousKey = 0;
        return 0;
    }
    edit.previousKey = key;
    if (key == 13) edit.action = 3;
    else if (!erasing) ++edit.cursor;
    return key;
}

void sampleDrivingInput(win32::WinApplication& app) {
    // 4904d0 returns player one's EA bindings at 6fd20c. Publish copies so
    // digital Xbox actions keep following EA if a keyboard binding changes.
    for (unsigned index = 4; index < gamepadBindings.size(); ++index)
        gamepadBindings[index].store(app.getMemory<uint32_t>(0x6fd20c + 4 * index),
                                     std::memory_order_relaxed);
    const uint32_t axes = gamepadAxes.load(std::memory_order_relaxed);
    const int touchAxis = steering.load(std::memory_order_relaxed);
    if (!axes && !touchAxis) return;
    // 48f5fa, 48f610 and 48f62d produce player one's native command bytes.
    // 48fa10 still owns local/IPX delivery. Byte three and player two are untouched.
    auto sampledSteering = app.getMemory<uint8_t>(0x79c338);
    auto sampledThrottle = app.getMemory<uint8_t>(0x79c339);
    auto sampledBrake = app.getMemory<uint8_t>(0x79c33a);
    if (!sampledSteering) sampledSteering = touchAxis ? uint8_t(touchAxis) : uint8_t(axes);
    sampledThrottle = std::max(uint8_t(sampledThrottle), uint8_t(axes >> 8));
    sampledBrake = std::max(uint8_t(sampledBrake), uint8_t(axes >> 16));
}

TimingLayout::TimingLayout(win32::WinApplication& app, uint32_t view, bool conversionPolice)
    : previous(timingTop), previousRows(timingRows), previousPolice(conversionPoliceTiming) {
    timingTop = requestedHudTop(app);
    timingRows = {};
    conversionPoliceTiming = conversionPolice;
    if (conversionPolice) return;
    const auto count = app.getMemory<uint32_t>(0x7254f8);
    if (view != 0 || count <= race_timing::rowLimit || count > 16) return;

    // 47ee80 has built the native timing rows in race order. The slot
    // at +20 is the native racer identity used by the text hitboxes.
    const auto local = app.getMemory<uint32_t>(0x6fd4f4);
    unsigned row = 0;
    while (row < count && app.getMemory<uint32_t>(0x725510 + 24 * row) != local)
        ++row;
    timingRows = race_timing::select(count, row);
}

TimingLayout::~TimingLayout() {
    timingTop = previous;
    timingRows = previousRows;
    conversionPoliceTiming = previousPolice;
}

unsigned visibleTimingRows(unsigned nativeCount) { return timingRows.visible(nativeCount); }
unsigned nextTimingRow(unsigned nativeRow) { return timingRows.next(nativeRow); }

void placeTiming(win32::WinApplication& app, uint32_t view) {
    if (view != 0) return;
    // 481c50 has calculated both Y endpoints. 47f650 uses them for
    // the panel and 48ae70 uses the same top for native text.
    const int top = app.getMemory<int32_t>(0x724780);
    const int bottom = app.getMemory<int32_t>(0x724788);
    const int height = int(app.getMemory<uint32_t>(0x7cdacc));
    const int64_t panelHeight = int64_t(bottom) - top;
    if (panelHeight <= 0 || panelHeight > height) return;
    int bottomAnchor = bottom;
    if (conversionPoliceTiming) {
        bottomAnchor = app.getMemory<int32_t>(0x7498a4);
        // An entrant who started as a runner has no police viewport anchor.
        // Reuse that view's native runner bottom edge after conversion.
        if (bottomAnchor < panelHeight || bottomAnchor > height)
            bottomAnchor = app.getMemory<int32_t>(0x749834);
    }
    if (bottomAnchor < panelHeight || bottomAnchor > height) return;
    const int desktopTop = bottomAnchor - int(panelHeight);
    const int target = timingTop < 0 ? desktopTop : std::min(timingTop, height - int(panelHeight));
    if (glide3_race::touchAudit.load(std::memory_order_relaxed)) {
        static std::array<int, 3> previous{};
        const std::array<int, 3> current{int(top), int(bottom), target - int(top)};
        if (current != previous) {
            previous = current;
            NFS_DIAGNOSTIC(std::fprintf(stderr, "[touch-timing] nativeY=%d,%d dy=%d\n", current[0], current[1], current[2]));
        }
    }
    app.getMemory<int32_t>(0x724788) = target + int(panelHeight);
    app.getMemory<int32_t>(0x724780) = target;
}

MinimapLayout::MinimapLayout(win32::WinApplication& game) : app(game) {
    const int targetTop = requestedHudTop(app);
    const auto width = app.getMemory<uint32_t>(0x7cdac8);
    const auto height = app.getMemory<uint32_t>(0x7cdacc);
    if (!width || !height) return;
    const unsigned count = app.getMemory<uint32_t>(0x6fd3b0) == 1 ? 2 : 1;
    for (unsigned i = 0; i < count; ++i) {
        // 48d110 sets the bounds and center. 481aa0 builds the textured
        // frame and tinted panel, consumed by the same HUD pass as the map.
        const uint32_t rect = 0x7925d8 + 16 * i;
        const float top = app.getMemory<float>(rect);
        const float left = app.getMemory<float>(rect + 4);
        const float bottom = app.getMemory<float>(rect + 8);
        const float right = app.getMemory<float>(rect + 12);
        if (!(left >= 0 && top >= 0 && right > left && bottom > top &&
              right <= width && bottom <= height)) continue;
        auto& view = views[i];
        if (targetTop >= 0) view.offset = top - std::min(float(targetTop), height - (bottom - top));
        if (view.offset != 0) {
            const uint32_t frame = app.getMemory<uint32_t>(0x791b40) + 1024 * i;
            const uint32_t panel = app.getMemory<uint32_t>(0x791b58) + 128 * i;
            if (!win32::MemMap::containsRange(frame, 32 * frameVertices) ||
                !win32::MemMap::containsRange(panel, 32 * panelVertices)) continue;
            view.rectY = rect;
            view.centerY = 0x792888 + 4 * i;
            view.frame = frame;
            view.panel = panel;
            view.top = top;
            view.bottom = bottom;
            view.center = app.getMemory<float>(view.centerY);
            app.getMemory<float>(view.rectY) = top - view.offset;
            app.getMemory<float>(view.rectY + 8) = bottom - view.offset;
            app.getMemory<float>(view.centerY) = view.center - view.offset;
            auto moveVertices = [&](uint32_t address, auto& saved) {
                for (unsigned n = 0; n < saved.size(); ++n) {
                    auto y = app.getMemory<float>(address + 32 * n + 4);
                    saved[n] = y;
                    y = saved[n] - view.offset;
                }
            };
            moveVertices(frame, view.frameY);
            moveVertices(panel, view.panelY);
        }
        if (i == 0 && glide3_race::touchAudit.load(std::memory_order_relaxed)) {
            static std::array<float, 5> previous{};
            const std::array<float, 5> current{left, top, right, bottom, view.offset};
            if (current != previous) {
                previous = current;
                NFS_DIAGNOSTIC(std::fprintf(stderr, "[touch-minimap] native=%g,%g,%g,%g dy=%g\n",
                             left, top, right, bottom, -view.offset));
            }
        }
    }
}

MinimapLayout::~MinimapLayout() {
    for (const auto& view : views) {
        if (!view.rectY) continue;
        app.getMemory<float>(view.rectY) = view.top;
        app.getMemory<float>(view.rectY + 8) = view.bottom;
        auto center = app.getMemory<float>(view.centerY);
        // Keep any native zoom recentering in its original coordinate space.
        center = center == view.center - view.offset ? view.center : float(center) + view.offset;
        auto restoreVertices = [&](uint32_t address, const auto& saved) {
            for (unsigned n = 0; n < saved.size(); ++n)
                app.getMemory<float>(address + 32 * n + 4) = saved[n];
        };
        restoreVertices(view.frame, view.frameY);
        restoreVertices(view.panel, view.panelY);
    }
}
}

extern "C" EMSCRIPTEN_KEEPALIVE void nfs_touch_steering(int value) {
    glide3_touch::steering.store(std::clamp(value, -128, 127), std::memory_order_relaxed);
}
extern "C" EMSCRIPTEN_KEEPALIVE void nfs_gamepad_axes(int steering, int throttle, int brake) {
    const uint32_t word = uint8_t(std::clamp(steering, -128, 127)) |
        (uint32_t(std::clamp(throttle, 0, 255)) << 8) | (uint32_t(std::clamp(brake, 0, 255)) << 16);
    glide3_touch::gamepadAxes.store(word, std::memory_order_relaxed);
}
extern "C" EMSCRIPTEN_KEEPALIVE bool nfs_gamepad_menu() {
    return glide3_touch::gamepadMenu.load(std::memory_order_relaxed);
}
extern "C" EMSCRIPTEN_KEEPALIVE unsigned nfs_gamepad_binding(unsigned index) {
    return index < glide3_touch::gamepadBindings.size()
        ? glide3_touch::gamepadBindings[index].load(std::memory_order_relaxed) : 0;
}
extern "C" EMSCRIPTEN_KEEPALIVE void nfs_touch_room_choice_sound() {
    glide3_touch::roomChoiceSound.fetch_add(1, std::memory_order_relaxed);
}
extern "C" EMSCRIPTEN_KEEPALIVE const void* nfs_touch_room_roster() {
    using namespace glide3_touch;
    static LobbyRosterView copy;
    const std::lock_guard<std::mutex> lock(rosterMutex);
    copy = visibleRoster;
    return &copy;
}

extern "C" EMSCRIPTEN_KEEPALIVE const void* nfs_global_player_name() {
    using namespace glide3_touch;
    static std::array<char, 11> copy;
    const std::lock_guard<std::mutex> lock(nameMutex);
    copy = playerName;
    return copy.data();
}

extern "C" EMSCRIPTEN_KEEPALIVE void nfs_touch_scroll_roster(int rows) {
    using namespace glide3_touch;
    const std::lock_guard<std::mutex> lock(rosterMutex);
    if (visibleRoster.count > 8) rosterSteps = std::clamp(rosterSteps + std::clamp(rows, -8, 8), -8, 8);
}
extern "C" EMSCRIPTEN_KEEPALIVE void nfs_touch_hud_top(float top) {
    if (!std::isfinite(top)) return;
    const auto value = top < 0.f ? UINT32_MAX : uint32_t(std::min(top, 1.f) * glide3_touch::layoutUnit);
    glide3_touch::hudTop.store(value, std::memory_order_relaxed);
}
extern "C" EMSCRIPTEN_KEEPALIVE bool nfs_touch_menu_presented() {
    return glide3_touch::menuPresented.load(std::memory_order_relaxed);
}
extern "C" EMSCRIPTEN_KEEPALIVE bool nfs_touch_intro_started() {
    return glide3_touch::introPresented.load(std::memory_order_relaxed) &&
           !glide3_touch::menuPresented.load(std::memory_order_relaxed);
}
extern "C" EMSCRIPTEN_KEEPALIVE const void* nfs_touch_name_view() {
    using namespace glide3_touch;
    static NameView copy;
    std::lock_guard<std::mutex> lock(nameMutex);
    copy = view;
    if (edit.action) copy.length |= 0x100;
    return &copy;
}
extern "C" EMSCRIPTEN_KEEPALIVE void* nfs_touch_name_buffer() { return glide3_touch::incoming.data(); }
extern "C" EMSCRIPTEN_KEEPALIVE bool nfs_touch_name_action(unsigned token, unsigned action, unsigned length) {
    using namespace glide3_touch;
    std::lock_guard<std::mutex> lock(nameMutex);
    if (!view.kind || token != view.token || edit.action || length > view.limit || (action != 1 && action != 2)) return false;
    if (std::any_of(incoming.begin(), incoming.begin() + length, [](uint8_t c){ return c < 32; })) return false;
    edit = {action, 0, 0, std::string(reinterpret_cast<const char*>(incoming.data()), length)};
    return true;
}
extern "C" EMSCRIPTEN_KEEPALIVE const void* nfs_touch_car_list() {
    using namespace glide3_touch;
    static CarListView copy;
    std::lock_guard<std::mutex> lock(carListMutex);
    copy = visibleCarList;
    return &copy;
}
extern "C" EMSCRIPTEN_KEEPALIVE bool nfs_touch_scroll_cars(unsigned token, int steps) {
    using namespace glide3_touch;
    std::lock_guard<std::mutex> lock(carListMutex);
    if (!token || token != visibleCarList.token) return false;
    if (!steps || (steps < 0 && carListSteps > 0) || (steps > 0 && carListSteps < 0))
        carListSteps = 0;
    carListSteps = std::clamp(carListSteps + std::clamp(steps, -32, 32), -32, 32);
    return true;
}
