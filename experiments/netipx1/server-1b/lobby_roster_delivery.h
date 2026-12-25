#pragma once

#include "ipx17a_role_boundary.h"

namespace ipx17a {

// An exhausted native send can leave a live peer with its previous lobby
// roster. Keep only that peer's latest native publication, scoped to its link.
class LobbyRosterDelivery {
    using Row = unsigned;
    struct Pending {
        std::array<uint8_t, ipx16b::expandedRosterBytes> body{};
        uint32_t peer = 0;
        uint32_t link = 0;
        uint32_t serial = 0;
        unsigned generation = 0;
        unsigned bytes = 0;
    };

public:
    LobbyRosterDelivery(win32::WinApplication* app, x86::CPU& cpu, bool enabled)
        : app_(app), cpu_(cpu), enabled_(enabled) {
        if (enabled_) {
            if (active_) std::abort();
            active_ = this;
        }
    }
    ~LobbyRosterDelivery() { if (enabled_) active_ = nullptr; }
    LobbyRosterDelivery(const LobbyRosterDelivery&) = delete;
    LobbyRosterDelivery& operator=(const LobbyRosterDelivery&) = delete;

    class NativeSend {
    public:
        NativeSend(win32::WinApplication* app, const x86::CPU& cpu) {
            if (!active_ || active_->app_ != app || &active_->cpu_ != &cpu ||
                uint32_t(cpu.ebx) != ipx16b::expandedRosterBytes ||
                !win32::MemMap::containsRange(cpu.edx, ipx16b::expandedRosterBytes) ||
                app->getMemory<uint32_t>(cpu.edx) != 1)
                return;
            const auto row = dedicatedLobbyPeerRow(app, cpu, cpu.eax);
            if (!row || !livePeerRecord(app, cpu.eax)) return;
            if (current_) std::abort();
            row_ = *row;
            item_.peer = cpu.eax;
            item_.link = app->getMemory<uint32_t>(item_.peer + 0x10);
            item_.generation = lobbyPeers[row_].generation;
            item_.bytes = cpu.ebx;
            std::memcpy(item_.body.data(), &app->getMemory<void>(cpu.edx), item_.bytes);
            current_ = this;
        }

        ~NativeSend() {
            if (current_ != this) return;
            current_ = nullptr;
            auto& entry = active_->pending_[row_];
            if (!active_->live(row_, item_)) return;
            if (sent_ && !entry.bytes) return;
            if (sent_) item_.serial = active_->lastQueued(item_);
            entry = item_;
            if (!sent_) NFS_DIAGNOSTIC(std::printf("[lobby-roster] retry pending row=%u\n", row_));
        }

        static void observeResult(const x86::CPU& cpu) {
            if (current_ && &active_->cpu_ == &cpu && cpu.eax)
                current_->sent_ = true;
        }

    private:
        inline static thread_local NativeSend* current_ = nullptr;
        Pending item_{};
        Row row_ = 0;
        bool sent_ = false;
    };

    template <class Call>
    bool service(Call call) {
        bool complete = true;
        for (unsigned row = 0; row < pending_.size(); ++row) {
            auto& item = pending_[row];
            if (!item.bytes) continue;
            if (!live(row, item)) {
                item = {};
                continue;
            }
            if (!item.serial) {
                const auto saved = cpu_;
                cpu_.esp -= ipx16b::expandedRosterBytes;
                if (!win32::MemMap::containsRange(cpu_.esp - 4, item.bytes + 4)) std::abort();
                std::memcpy(&app_->getMemory<void>(cpu_.esp), item.body.data(), item.bytes);
                cpu_.eax = item.peer;
                cpu_.edx = cpu_.esp;
                cpu_.ebx = item.bytes;
                const bool queued = call(app_, cpu_, 0x4f5310, false) != 0;
                cpu_ = saved;
                if (!live(row, item)) {
                    item = {};
                    continue;
                }
                if (queued) item.serial = lastQueued(item);
            }
            // EA's cumulative ACK frees native records in order. The phase-1
            // command stays behind this publication even if a link stalls.
            if (item.serial && app_->getMemory<uint32_t>(item.link + 0x34) >= item.serial) {
                NFS_DIAGNOSTIC(std::printf("[lobby-roster] retry acknowledged row=%u serial=%u\n",
                                           row, item.serial));
                item = {};
            } else complete = false;
        }
        return complete;
    }

private:
    bool live(Row row, const Pending& item) const {
        return dedicatedLobbyPeerRow(app_, cpu_, item.peer) == row && livePeerRecord(app_, item.peer) &&
            lobbyPeers[row].generation == item.generation && !lobbyPeers[row].released &&
            app_->getMemory<uint32_t>(item.peer + 0x10) == item.link && item.link &&
            win32::MemMap::containsRange(item.link + 0x30, 8);
    }
    uint32_t lastQueued(const Pending& item) const {
        return uint32_t(app_->getMemory<uint32_t>(item.link + 0x30)) - 1;
    }
    inline static LobbyRosterDelivery* active_ = nullptr;
    win32::WinApplication* app_;
    x86::CPU& cpu_;
    bool enabled_;
    std::array<Pending, ipx16b::remoteCapacity> pending_{};
};

} // namespace ipx17a
