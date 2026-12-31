#pragma once
#include <array>
#include <cstdint>
#include "race_timing_rows.h"

namespace win32 { class WinApplication; }
namespace x86 { struct CPU; }

namespace glide3_touch {
void frontendPoll();
bool takeRoomChoiceSound();
class LobbyRosterLayout {
public:
    LobbyRosterLayout(win32::WinApplication& app, const x86::CPU& cpu, int x, int y);
    unsigned nativeRow(unsigned row) const;
    void drawOccupancy(win32::WinApplication& app, x86::CPU& cpu,
                       void (*draw)(win32::WinApplication*, x86::CPU&), int x, int y) const;
    void preservePoliceCount(win32::WinApplication& app) const;

private:
    std::array<unsigned, 8> rows{};
    unsigned occupiedCount = 0;
    int policeCount = -1;
};
void introFrame();
void introPublication();
void presented(win32::WinApplication& app);
void nameField(win32::WinApplication& app, int x, int y, int width, int height);
void sampleDrivingInput(win32::WinApplication& app);
enum class CarList { Setup, Detail };
void carListDraw(win32::WinApplication& app, CarList kind, uint32_t widget, int x, int y, int width, int height);
void carListArrow(CarList kind, uint32_t widget, int x, int y, int step);
int carListScrollRow(win32::WinApplication& app, CarList kind, uint32_t widget, int mouseRow, int count);
void placeTiming(win32::WinApplication& app, uint32_t view);
class TimingLayout {
public:
    TimingLayout(win32::WinApplication& app, uint32_t view, bool conversionPolice = false);
    ~TimingLayout();
    TimingLayout(const TimingLayout&) = delete;
    TimingLayout& operator=(const TimingLayout&) = delete;
private:
    int previous;
    race_timing::Rows previousRows;
    bool previousPolice;
};
unsigned visibleTimingRows(unsigned nativeCount);
unsigned nextTimingRow(unsigned nativeRow);

unsigned frontendKey(win32::WinApplication& app);

class MinimapLayout {
public:
    explicit MinimapLayout(win32::WinApplication& app);
    ~MinimapLayout();
    MinimapLayout(const MinimapLayout&) = delete;
    MinimapLayout& operator=(const MinimapLayout&) = delete;

private:
    static constexpr unsigned frameVertices = 32, panelVertices = 4;
    struct View {
        uint32_t rectY = 0, centerY = 0, frame = 0, panel = 0;
        float offset = 0, top = 0, bottom = 0, center = 0;
        std::array<float, frameVertices> frameY;
        std::array<float, panelVertices> panelY;
    };
    win32::WinApplication& app;
    std::array<View, 2> views;
};
}
