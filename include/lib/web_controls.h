#pragma once

#include <lib/frontend_text_ids.h>

#include <lib/winapp.h>

#include <cstring>
#include <fstream>
#include <string>

namespace web_controls {

inline constexpr unsigned firstText = frontend_text_ids::controlsBase;
inline constexpr unsigned capacity = frontend_text_ids::controlsCapacity;

class Text final : public win32::GenericResource {
public:
    static inline Text* active = nullptr;

    explicit Text(win32::WinApplication& app) : block_(capacity * stride)
    {
        std::ifstream source("/game/web-controls.txt");
        std::string label;
        while (std::getline(source, label)) {
            if (count_ == capacity || label.empty() || label.size() >= stride) {
                count_ = 0;
                break;
            }
            std::memcpy(&app.getMemory<char>(address(count_)), label.c_str(), label.size() + 1);
            ++count_;
        }
        active = this;
    }

    ~Text() override { active = nullptr; }

    unsigned address(unsigned index) const { return block_.getBlockStart() + stride * index; }
    unsigned count() const { return count_; }

private:
    static constexpr unsigned stride = 96;
    win32::MemMap block_;
    unsigned count_ = 0;
};

inline bool resolve(win32::WinApplication& app, x86::CPU& cpu)
{
    const unsigned row = unsigned(cpu.eax) - firstText;
    if (row >= capacity)
        return false;
    if (!Text::active)
        app.allocateResource(new Text(app));
    if (row >= Text::active->count())
        return false;
    cpu.eax = Text::active->address(row);
    cpu.esp += 4;
    return true;
}

} // namespace web_controls
