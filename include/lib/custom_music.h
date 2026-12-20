#pragma once

#include <lib/frontend_text_ids.h>

#include <algorithm>
#include <array>
#include <atomic>
#include <cstdio>
#include <cstring>
#include <string>
#include <string_view>
#include <utility>
#include <vector>
#include <lib/memmap.h>
#include <lib/winapp.h>

namespace custom_music {

using Word = uint32_t;
constexpr unsigned titleWidth = 112, maxOriginal = 32;
constexpr unsigned labelBase = frontend_text_ids::musicBase;
constexpr unsigned labelStride = frontend_text_ids::musicStride;
constexpr std::array<Word, 2> nativeSelection{0x6fbbe4, 0x6fbbe0};
constexpr std::array<Word, 2> nativeVolume{0x6fbbe8, 0x6fbbf0};
constexpr std::array<Word, 2> nativeLabels{0x556336, 0x556314};
constexpr std::array<std::string_view, 3> modes{"Original", "Custom - Shuffle", "Mixed - Shuffle"};
constexpr unsigned firstTrack = modes.size();
constexpr unsigned maxTracks = labelStride - firstTrack;
constexpr unsigned listBytes = 4 + 2 * (labelStride + maxOriginal + 1);
constexpr unsigned mixBytes = 256 * 2 * sizeof(float);

enum Phase : unsigned { Stopped, Menu, Race, Suspended, Loading };
inline std::atomic<Word> state{0}, draft{0}, saved{0}, soundtrack{0}, silentPhase{0};
inline Phase phase = Stopped;

struct Group {
    unsigned preference = 0, draft = 0, nativeCount = 0, shown = 0;
    std::vector<std::string> labels;
};

class Library final : public win32::GenericResource {
public:
    static inline Library* active = nullptr;

    Library(win32::WinApplication* app, std::array<Group, frontend_text_ids::musicGroups> groups)
        : groups_(std::move(groups)), area_(frontend_text_ids::musicGroups * (listBytes + labelStride * titleWidth) + mixBytes)
    {
        for (unsigned group = 0; group < groups_.size(); ++group) {
            auto& entry = groups_[group];
            if (entry.labels.empty()) continue;
            auto* rows = &app->getMemory<uint16_t>(list(group));
            for (unsigned row = 0; row < firstTrack + entry.labels.size(); ++row) {
                rows[row] = labelBase + group * labelStride + row;
                const std::string_view name = row < firstTrack ? modes[row] : entry.labels[row - firstTrack];
                auto* target = &app->getMemory<char>(title(group, row));
                const auto size = std::min(name.size(), size_t(titleWidth - 1));
                std::memcpy(target, name.data(), size);
                target[size] = 0;
            }
            const unsigned customRows = firstTrack + entry.labels.size();
            while (entry.nativeCount < maxOriginal) {
                const auto label = app->getMemory<uint16_t>(nativeLabels[group] + 2 * entry.nativeCount);
                if (!label) break;
                rows[customRows + entry.nativeCount++] = label;
            }
            rows[customRows + entry.nativeCount] = 0;
            app->getMemory<Word>(selection(group)) = entry.preference;
        }
        active = this;
        publish();
    }

    ~Library() override { active = nullptr; }

    Group& group(unsigned index) { return groups_[index]; }
    Word selection(unsigned group) const
    {
        return area_.getBlockStart() + group * (listBytes + labelStride * titleWidth);
    }
    Word list(unsigned group) const { return selection(group) + 4; }
    Word title(unsigned group, unsigned row) const { return selection(group) + listBytes + row * titleWidth; }
    Word mix() const { return area_.getBlockStart() + frontend_text_ids::musicGroups * (listBytes + labelStride * titleWidth); }

    void open(win32::WinApplication* app)
    {
        editing_ = true;
        for (unsigned i = 0; i < groups_.size(); ++i) {
            auto& entry = groups_[i];
            if (entry.labels.empty()) continue;
            entry.shown = entry.draft = entry.preference;
            app->getMemory<Word>(selection(i)) = entry.shown;
        }
        publish();
    }

    void update(win32::WinApplication* app)
    {
        if (!editing_) return;
        for (unsigned i = 0; i < groups_.size(); ++i) {
            auto& entry = groups_[i];
            if (entry.labels.empty()) continue;
            const Word row = app->getMemory<Word>(selection(i));
            const unsigned customRows = firstTrack + entry.labels.size();
            if (row == entry.shown || row >= customRows + entry.nativeCount) continue;
            entry.shown = row;
            entry.draft = row < customRows ? row : 0u;
            if (row >= customRows) app->getMemory<Word>(nativeSelection[i]) = row - customRows;
        }
        publish();
    }

    void close(win32::WinApplication* app, bool cancel)
    {
        if (!editing_) return;
        if (!cancel) update(app);
        editing_ = false;
        for (auto& entry : groups_) {
            if (cancel) entry.draft = entry.preference;
            else entry.preference = entry.draft;
        }
        publish();
    }

private:
    void publish() const
    {
        draft.store(groups_[0].draft | (groups_[1].draft << 16), std::memory_order_relaxed);
        saved.store(groups_[0].preference | (groups_[1].preference << 16), std::memory_order_relaxed);
    }

    std::array<Group, frontend_text_ids::musicGroups> groups_;
    win32::MemMap area_;
    bool editing_ = false;
};

inline void load(win32::WinApplication* app)
{
    static bool attempted = false;
    if (attempted) return;
    attempted = true;
    auto* file = std::fopen("/game/custom-music.tsv", "rb");
    if (!file) return;
    std::array<Group, frontend_text_ids::musicGroups> groups;
    unsigned menu = 0, race = 0;
    char line[titleWidth + 4];
    if (std::fgets(line, sizeof(line), file) && std::sscanf(line, "%u\t%u", &menu, &race) == 2) {
        while (std::fgets(line, sizeof(line), file)) {
            if ((line[0] != 'M' && line[0] != 'R') || line[1] != '\t') continue;
            auto& labels = groups[line[0] == 'R'].labels;
            if (labels.size() < maxTracks) labels.emplace_back(line + 2, std::strcspn(line + 2, "\r\n"));
        }
    }
    std::fclose(file);
    groups[0].preference = groups[0].draft = menu < firstTrack + groups[0].labels.size() ? menu : 0;
    groups[1].preference = groups[1].draft = race < firstTrack + groups[1].labels.size() ? race : 0;
    if (!groups[0].labels.empty() || !groups[1].labels.empty())
        app->allocateResource(new Library(app, std::move(groups)));
}

inline void transition(Phase next)
{
    phase = next;
    if (Library::active) {
        const auto prior = state.load(std::memory_order_relaxed);
        state.store((prior & ~0xffu) | next, std::memory_order_relaxed);
    }
}

inline void sample(win32::WinApplication* app, Phase next)
{
    phase = next;
    if (!Library::active) return;
    const auto gain = [&](unsigned i) { return std::min(127u, Word(app->getMemory<Word>(nativeVolume[i]))); };
    state.store(next | (gain(0) << 8) | (gain(1) << 16), std::memory_order_relaxed);
    soundtrack.store(app->getMemory<Word>(0x564690), std::memory_order_relaxed);
}

inline void frontend(win32::WinApplication* app)
{
    load(app);
    if (phase != Race && phase != Loading && phase != Suspended) sample(app, Menu);
    else sample(app, phase);
}

inline void openOptions(win32::WinApplication* app)
{
    load(app);
    if (Library::active) Library::active->open(app);
}

inline void updateOptions(win32::WinApplication* app)
{
    if (Library::active) Library::active->update(app);
}

inline void closeOptions(win32::WinApplication* app, bool cancel)
{
    if (Library::active) Library::active->close(app, cancel);
}

enum class List { Labels, Auxiliary };
inline bool list(win32::WinApplication* app, x86::CPU& cpu, List kind)
{
    auto* library = Library::active;
    if (!library) return false;
    unsigned index = 0;
    if (cpu.eax == 0x5382a8) index = 1;
    else if (cpu.eax != 0x5382b4) {
        if (!win32::MemMap::containsRange(cpu.eax, 10)) return false;
        const auto* name = &app->getMemory<char>(cpu.eax);
        if (!std::memcmp(name, "tunenames", 10)) index = 1;
        else if (std::memcmp(name, "menutunes", 10)) return false;
    }
    if (library->group(index).labels.empty()) return false;
    if (kind == List::Labels) {
        if (!win32::MemMap::containsRange(cpu.edx, sizeof(Word))) return false;
        app->getMemory<Word>(cpu.edx) = library->selection(index);
        cpu.eax = library->list(index);
    } else {
        cpu.eax = 0; // Original tune lists have no per-row colour or eligibility array.
    }
    cpu.esp += 4;
    return true;
}

inline bool text(x86::CPU& cpu)
{
    auto* library = Library::active;
    const Word id = cpu.eax;
    if (!library || id < labelBase || id >= labelBase + frontend_text_ids::musicGroups * labelStride) return false;
    const unsigned group = (id - labelBase) / labelStride, row = (id - labelBase) % labelStride;
    if (library->group(group).labels.empty() || row >= firstTrack + library->group(group).labels.size()) return false;
    cpu.eax = library->title(group, row);
    cpu.esp += 4;
    return true;
}

inline Word mixDestination(win32::WinApplication* app, const x86::CPU& cpu, Word frames)
{
    // Keep EA's resampler, cursors, callbacks and gains. Redirect only the
    // active music stream's additions away from the shared effects buffer.
    auto* library = Library::active;
    const auto mute = silentPhase.load(std::memory_order_relaxed);
    if (!library || !mute || mute != phase) return cpu.eax;
    const Word handle = app->getMemory<Word>(0x564690), slot = handle & 31;
    if (int32_t(handle) < 0 || slot >= 16 || cpu.esi != 0x9fbcb4 + slot * 0xde4) return cpu.eax;
    const Word channel = 0xa09b3c + slot * 96;
    if (!app->getMemory<uint8_t>(channel + 0xc) || app->getMemory<Word>(channel) != handle) return cpu.eax;
    const unsigned shift = app->getMemory<uint8_t>(0x9f6a5a);
    if (shift > 1 || !frames || frames > 256) return cpu.eax;
    const Word bytes = (frames << shift) * sizeof(float);
    if (!win32::MemMap::containsRange(cpu.eax, bytes)) return cpu.eax;
    const auto scratch = library->mix();
    std::memcpy(&app->getMemory<char>(scratch), &app->getMemory<char>(cpu.eax), bytes);
    return scratch;
}

}
