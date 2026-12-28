#pragma once

#include <lib/addon_garage.h>

#include "conversion_asset_trial.h"

namespace conversion_asset_trial {

class SummarySheet {
public:
    explicit SummarySheet(WinApplication* app) : app_(app) {
        if (!raceSummary.generation) return;
        const auto page = addon_garage::menuName(app);
        if (!addon_garage::equals(app, page, "postgame")) {
            for (const char* lobby : {"setup", "setux", "main", "cstmain", "mainmult", "connect"}) {
                if (!addon_garage::equals(app, page, lobby)) continue;
                raceSummary = {};
                break;
            }
            return;
        }
        const auto descriptor = read(*app, 0x559230);
        if (!MemMap::containsRange(descriptor, 0x1a)) return;
        const auto first = unsigned(app->getMemory<uint16_t>(descriptor + 0x18));
        for (unsigned i = first; i < 2000 && size_ < widgets_.size(); ++i) {
            const uint32_t widget = 0x604ee0 + i * 188;
            if (!MemMap::containsRange(widget, 0x3c) || !read(*app, widget)) break;
            const auto link = read(*app, widget + 0x10);
            if (!addon_garage::equals(app, link, "RACESUMMARY_SHEET") &&
                !addon_garage::equals(app, link, "COP_SHEET")) continue;
            const auto flags = uint8_t(app->getMemory<uint8_t>(widget + 5));
            if (flags & 0x10) continue;
            const auto draw = read(*app, widget + 0x2c);
            if (!draw) continue;
            // 44a5d1 checks this flag before calling the sheet renderer.
            widgets_[size_++] = {widget + 5, flags};
            app->getMemory<uint8_t>(widget + 5) = flags | 0x10;
        }
    }

    ~SummarySheet() {
        for (std::size_t i = 0; i < size_; ++i)
            app_->getMemory<uint8_t>(widgets_[i].flagsAddress) = widgets_[i].flags;
    }

    SummarySheet(const SummarySheet&) = delete;
    SummarySheet& operator=(const SummarySheet&) = delete;
    bool visible() const { return size_ != 0; }

private:
    struct Widget { uint32_t flagsAddress; uint8_t flags; };
    WinApplication* app_;
    std::array<Widget, 2> widgets_{};
    std::size_t size_ = 0;
};

inline void drawSummary(WinApplication* app, const x86::CPU& cpu, const SummarySheet& sheet) {
    if (!sheet.visible() || !raceSummary.count || !app->executionContextHeld(cpu)) return;
    const addon_garage::Draw draw(app, cpu, addon_garage::menu(app));
    constexpr int rowsPerColumn = 12;
    constexpr int left = 162;
    constexpr int panelWidth = 445;
    const auto& result = raceSummary;
    const auto columns = int((result.count + rowsPerColumn - 1) / rowsPerColumn);
    const int columnWidth = (panelWidth - 20) / columns;
    const int rows = std::min(rowsPerColumn, int(result.count));
    draw.panel(left, 173, panelWidth, 42 + 13 * rows);
    const char* title = "Conversion - Race ended";
    if (result.outcome == conversion::Outcome::PoliceWin) title = "Conversion - Police win";
    if (result.outcome == conversion::Outcome::Escapes) title = "Conversion - Runners escaped";
    draw.line(title, left + 10, 180, addon_garage::yellow);
    draw.line(std::string("Initial officer: ") + result.initial.name.data(), left + 10, 195, addon_garage::blue);
    for (std::size_t i = 0; i < result.count; ++i) {
        const auto& driver = result.drivers[i];
        const auto status = driver.escaped ? std::string("Escaped") :
            std::to_string(driver.conversions) + (driver.conversions == 1 ? " conversion" : " conversions");
        const std::string suffix = " - " + status;
        const auto label = draw.clipped(driver.name.data(), columnWidth - 4 - draw.width(suffix)) + suffix;
        draw.line(label, left + 10 + int(i / rowsPerColumn) * columnWidth,
                  212 + 13 * int(i % rowsPerColumn), driver.escaped ? addon_garage::yellow : addon_garage::blue);
    }
}

} // namespace conversion_asset_trial
