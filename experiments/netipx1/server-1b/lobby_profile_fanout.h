#pragma once

#include "ipx17a_role_boundary.h"
#include "../guest.h"
#include <deque>

namespace ipx17a {

// The receiver calls the blocking native broadcast after it has updated the
// profile table. Let the dedicated lobby thread make that one call so that
// the original socket receiver can process the ACKs that unblock it.
class LobbyProfileFanout {
public:
    LobbyProfileFanout(win32::WinApplication* app, x86::CPU& cpu, bool enabled)
        : app_(app), cpu_(cpu), enabled_(enabled) {
        if (enabled_) {
            if (active_) std::abort();
            active_ = this;
        }
    }

    ~LobbyProfileFanout() {
        if (enabled_) active_ = nullptr;
    }

    LobbyProfileFanout(const LobbyProfileFanout&) = delete;
    LobbyProfileFanout& operator=(const LobbyProfileFanout&) = delete;

    bool empty() const { return profiles_.empty(); }

    template <class Call>
    void sendNext(Call call) {
        if (empty()) return;
        const auto profile = profiles_.front();
        profiles_.pop_front();
        if (profile.row >= lobbySlotOrder.size() || profile.node != lobbySlotOrder[profile.row].node)
            return; // EA invalidated the old row during native compaction.

        const auto saved = cpu_;
        cpu_.esp -= ipx16b::readyRowSize;
        if (!win32::MemMap::containsRange(cpu_.esp - 4, ipx16b::readyRowSize + 4)) std::abort();
        std::memcpy(&app_->getMemory<void>(cpu_.esp), profile.bytes.data(), profile.bytes.size());
        cpu_.edx = cpu_.esp;
        cpu_.eax = 0;
        cpu_.ebx = ipx16b::readyRowSize;
        call(app_, cpu_, 0x4a60e0, false);
        cpu_ = saved;
    }

    static bool enqueue(win32::WinApplication* app, const x86::CPU& cpu) {
        if (!active_ || active_->app_ != app || cpu.terminate ||
            !netipx1::inNativeIpxReceiver(app, cpu) || !app->executionContextHeld(cpu) ||
            !ipx16b::dedicatedLobbyCapacity(app) || app->getMemory<uint32_t>(0x6fd3b0) != 4 ||
            app->getMemory<uint32_t>(0x7a22e0) != 3 || app->getMemory<uint32_t>(0x7a22e4) != 1 ||
            app->getMemory<uint16_t>(0x7a22da) != 1 || app->getMemory<uint16_t>(0x7a22dc) ||
            app->getMemory<uint16_t>(localMachineAddress) || cpu.eax != 0 ||
            cpu.ebx != ipx16b::readyRowSize || !win32::MemMap::containsRange(cpu.edx, ipx16b::readyRowSize) ||
            app->getMemory<uint32_t>(cpu.edx) != 3)
            return false;
        const unsigned row = app->getMemory<uint32_t>(cpu.edx + 4);
        if (row >= lobbySlotOrder.size()) return false;
        auto& profile = active_->profiles_.emplace_back();
        profile.row = row;
        profile.node = lobbySlotOrder[row].node;
        std::memcpy(profile.bytes.data(), &app->getMemory<void>(cpu.edx), profile.bytes.size());
        return true;
    }

private:
    struct Profile {
        unsigned row;
        std::array<uint8_t, 6> node;
        std::array<uint8_t, ipx16b::readyRowSize> bytes;
    };
    // Accessed only under admission to this process's EA execution context.
    inline static LobbyProfileFanout* active_ = nullptr;
    win32::WinApplication* app_;
    x86::CPU& cpu_;
    bool enabled_;
    std::deque<Profile> profiles_;
};

inline bool queueLobbyProfileFanout(win32::WinApplication* app, const x86::CPU& cpu) {
    return LobbyProfileFanout::enqueue(app, cpu);
}

} // namespace ipx17a
