#pragma once

#include <lib/addon_garage.h>
#include <lib/custom_event_files.h>
#if NFS_CONVERSION_LOCAL_TRIAL
#include <lib/conversion_rules.h>
#endif
#include <lib/diagnostic_logging.h>
#include <lib/frontend_text_ids.h>

#ifdef __EMSCRIPTEN__
#include <emscripten/threading.h>
#endif

#include <sstream>
#include <optional>

namespace custom_event {

using Word = uint32_t;
inline constexpr unsigned textBase = frontend_text_ids::customEventBase;
inline constexpr unsigned capacity = frontend_text_ids::customEventTrackCapacity;
inline constexpr std::array<const char*, 26> labels{
    "Custom Event", "Track", "Preparing track...", "Track unavailable", "Options unavailable for this track",
    "Single Race", "Hot Pursuit", "Tournament", "Knockout",
    "Round", "Number of Rounds", "1", "2", "3", "4", "5", "6", "7", "8",
    "Tracks 1-10", "Tracks 11-20", "Tracks 21-30", "Tracks 31-40",
    "Tracks 41-50", "Tracks 51-60", "Tracks 61-64"};
inline constexpr unsigned trackBase = textBase + labels.size();
// The native IPX track list reserves the first ID after the last circuit.
inline constexpr unsigned roomTextBase = trackBase + capacity + 1;
inline constexpr std::array<const char*, 15> roomLabels{
    "9", "10", "11", "12", "13", "14", "15", "Apply Event", "Select valid circuits and rounds",
    "Single Race", "Custom Event", "Conversion", "Select a civilian car for Conversion", "Laps", "Automatic"};
inline constexpr unsigned trafficTextBase = roomTextBase + roomLabels.size();
inline constexpr std::array<const char*, 5> trafficLabels{
    "Off", "Original (8)", "Medium (16)", "High (24)", "Rush Hour (40)"};
inline constexpr unsigned opponentsTextBase = trafficTextBase + trafficLabels.size();
inline constexpr unsigned opponentChoices = 16;
inline constexpr unsigned roomHeaderId = roomTextBase + 9;
inline constexpr unsigned roomModeLabelId = roomTextBase + 10;
inline constexpr std::array<const char*, 6> roomNativeModeLabels{
    "Single Race", "Hot Pursuit", "Knockout (Beginner)", "Knockout (Expert)",
    "Tournament (Beginner)", "Tournament (Expert)"};
inline constexpr std::array<Word, 4> nativeModes{0, 3, 1, 2};
inline constexpr unsigned conversionMode = nativeModes.size();
inline constexpr unsigned conversionLabelId = roomTextBase + 11;
#if NFS_CONVERSION_ROOM
inline constexpr bool roomConversionAvailable = true;
#else
inline constexpr bool roomConversionAvailable = false;
#endif
#if NFS_CONVERSION_LOCAL_TRIAL
inline constexpr bool localConversionAvailable = true;
#else
inline constexpr bool localConversionAvailable = false;
#endif
inline constexpr unsigned originalCount = addon_garage::tracks.size();
inline constexpr unsigned maxRounds = 8;
inline constexpr unsigned maxRoomRounds = 15;
inline constexpr unsigned maxLocalRounds = 15;
inline constexpr unsigned pageSize = 10;
static_assert(labels.size() == frontend_text_ids::customEventFixedLabels);
static_assert(opponentsTextBase + opponentChoices <= frontend_text_ids::controlsBase);
inline constexpr uint16_t roundLabel(unsigned ordinal) {
    return uint16_t(ordinal <= maxRounds ? textBase + 10 + ordinal :
        roomTextBase + ordinal - maxRounds - 1);
}
inline std::vector<char> roomRecords;
inline bool roomEditorRequested = false;
inline bool roomEditorEligible = false;
inline bool openConversionEditor = false;

inline void requestRoomEditor(bool conversion = false) {
    roomEditorRequested = true;
    openConversionEditor = conversion;
}
inline bool roomEditorMode(win32::WinApplication* app) {
    const unsigned mode = app->getMemory<Word>(0x6fd3b8);
    return mode == 0 || (roomConversionAvailable && mode == 3);
}
#if NFS_DIAGNOSTICS
inline unsigned long long roomSummarySites = 0;

inline void traceRoomSummary(win32::WinApplication* app, const x86::CPU& cpu, unsigned site, unsigned index)
{
    if (!roomSeriesActive.load(std::memory_order_acquire) || !app->executionContextHeld(cpu))
        return;
    const unsigned request = app->getMemory<uint16_t>(0x7a229c);
    if (site == 0x4415bd && request != 33)
        return;
    const auto bit = 1ULL << index;
    if (roomSummarySites & bit)
        return;
    roomSummarySites |= bit;
    std::printf("[custom-event-client-summary] site=%06x eax=%u session=%u phase=%u request=%u cancelled=%u reason=%u\n",
        site, Word(cpu.eax), Word(app->getMemory<Word>(0x7a22e0)), Word(app->getMemory<Word>(0x7a22e4)),
        request, unsigned(app->getMemory<uint16_t>(0x7a22dc)), Word(app->getMemory<Word>(0x7d36b4)));
}
#endif

inline constexpr Word recordsPointer = 0x559408;
inline constexpr unsigned recordsSize = 0x4197c;

inline Word liveRecords(win32::WinApplication* app)
{
    const Word address = app->getMemory<Word>(recordsPointer);
    return address && win32::MemMap::containsRange(address, recordsSize) ? address : 0;
}

inline void resetLiveRecords(win32::WinApplication* app)
{
    if (const Word records = liveRecords(app)) {
        // Same initial image as EA's missing-file branch at 0x44f58b-0x44f5a4.
        std::memset(&app->getMemory<char>(records), 0, recordsSize);
        app->getMemory<Word>(records) = 0x10;
    }
}

inline void beginRecords(win32::WinApplication* app, std::vector<char>& previous)
{
    previous.clear();
    if (const Word records = liveRecords(app)) {
        const char* data = &app->getMemory<char>(records);
        previous.assign(data, data + recordsSize);
        resetLiveRecords(app);
    }
}

inline void restoreRecords(win32::WinApplication* app, x86::CPU& cpu,
                           std::vector<char>& previous, std::atomic<bool>& isolated)
{
    const auto call = [&](Word address) {
        auto copy = cpu;
        copy.esp -= 4;
        app->dynamic_call(address, copy);
        if (copy.terminate)
            cpu.terminate = true;
    };
    if (previous.empty() && liveRecords(app)) {
        // EA's native writer retires its buffer. Keep the temporary file route
        // active until this function returns.
        call(0x44f5f0);
        if (cpu.terminate)
            return;
    }
    isolated.store(false, std::memory_order_release);
    if (!previous.empty()) {
        if (!liveRecords(app))
            call(0x44f510);
        if (const Word records = liveRecords(app))
            std::memcpy(&app->getMemory<char>(records), previous.data(), recordsSize);
    }
    previous.clear();
}

struct Track {
    std::string id, name;
    unsigned profile, variants;
};

class Menu final : public win32::GenericResource {
public:
    static inline Menu* active = nullptr;

    explicit Menu(win32::WinApplication* app) : area_(listOffset + listStride * 8)
    {
        for (unsigned i = 0; i < labels.size(); ++i)
            put(app, text(textBase + i), labels[i]);
        for (unsigned i = 0; i < roomLabels.size(); ++i)
            put(app, text(roomTextBase + i), roomLabels[i]);
        for (unsigned i = 0; i < trafficLabels.size(); ++i)
            put(app, text(trafficTextBase + i), trafficLabels[i]);
        setOpponentLabels(app, false);
        for (unsigned i = 0; i < addon_garage::tracks.size(); ++i)
            tracks.push_back({{}, addon_garage::tracks[i], i, 63});
        std::ifstream catalogue("/nfs3-custom-tracks/catalogue.tsv");
        std::string line;
        if (std::getline(catalogue, line) && line == "NFS3-TRACKS-1") {
            while (tracks.size() < capacity && std::getline(catalogue, line)) {
                std::istringstream row(line);
                Track track;
                if (!(row >> track.id >> track.profile >> track.variants) || row.get() != '\t' ||
                    !std::getline(row, track.name) || track.profile > 7 || track.variants > 63 ||
                    track.name.empty() || track.name.size() >= stride || track.id.size() > 31)
                    break;
                tracks.push_back(std::move(track));
            }
        }
        app->getMemory<Word>(selection()) = 0;
        app->getMemory<Word>(trackCursor()) = 0;
        for (unsigned i = 0; i < tracks.size(); ++i) {
            put(app, text(trackBase + i), tracks[i].name);
        }
        setTrackPage(app, 0);
        app->getMemory<Word>(modeSelection()) = 0;
        for (unsigned i = 0; i < nativeModes.size(); ++i) {
            app->getMemory<uint16_t>(modeList() + 2 * i) = textBase + 5 + i;
            app->getMemory<uint16_t>(modeFlags() + 2 * i) = 1;
        }
        unsigned modeCount = nativeModes.size();
        if constexpr (localConversionAvailable) {
            app->getMemory<uint16_t>(modeList() + 2 * modeCount) = conversionLabelId;
            app->getMemory<uint16_t>(modeFlags() + 2 * modeCount++) = 1;
        }
        app->getMemory<uint16_t>(modeList() + 2 * modeCount) = 0;
        for (unsigned listIndex = 1; listIndex <= 7; ++listIndex) {
            app->getMemory<Word>(extraSelection(listIndex)) = 0;
            for (unsigned i = 0; i < maxChoices - 1; ++i)
                app->getMemory<uint16_t>(extraFlags(listIndex) + 2 * i) = 1;
        }
        for (unsigned i = 0; i < trafficLabels.size(); ++i)
            app->getMemory<uint16_t>(extraList(6) + 2 * i) = trafficTextBase + i;
        app->getMemory<uint16_t>(extraList(6) + 2 * trafficLabels.size()) = 0;
        for (unsigned i = 0; i < opponentChoices; ++i)
            app->getMemory<uint16_t>(extraList(7) + 2 * i) = opponentsTextBase + i;
        app->getMemory<uint16_t>(extraList(7) + 2 * opponentChoices) = 0;
        app->getMemory<uint16_t>(extraList(4)) = textBase + 7;
        app->getMemory<uint16_t>(extraList(4) + 2) = textBase + 8;
        if constexpr (roomConversionAvailable)
            app->getMemory<uint16_t>(extraList(4) + 4) = conversionLabelId;
        app->getMemory<uint16_t>(extraList(4) + (roomConversionAvailable ? 6 : 4)) = 0;
        for (unsigned i = 0; i < maxLocalRounds - 1; ++i)
            app->getMemory<uint16_t>(extraList(2) + 2 * i) = roundLabel(i + 2);
        app->getMemory<uint16_t>(extraList(2) + 2 * (maxLocalRounds - 1)) = 0;
        for (unsigned i = 0; i < pages(); ++i) {
            app->getMemory<uint16_t>(extraList(3) + 2 * i) = textBase + 19 + i;
            const unsigned first = i * pageSize + 1;
            const unsigned last = std::min(first + pageSize - 1, unsigned(tracks.size()));
            put(app, text(textBase + 19 + i), first == last ? "Track " + std::to_string(first) :
                "Tracks " + std::to_string(first) + '-' + std::to_string(last));
        }
        app->getMemory<uint16_t>(extraList(3) + 2 * pages()) = 0;
        active = this;
    }

    ~Menu() override { active = nullptr; }

    Word text(unsigned id) const { return selection() + textOffset + stride * (id - textBase); }
    Word selection() const { return area_.getBlockStart(); }
    Word trackCursor() const { return selection() + 4; }
    Word list() const { return trackCursor() + 4; }
    Word flags() const { return list() + 2 * (capacity + 1); }
    Word modeSelection() const { return extraSelection(0); }
    Word modeList() const { return extraList(0); }
    Word modeFlags() const { return extraFlags(0); }
    Word roomRaceList() const { return extraList(5); }
    Word roomRaceFlags() const { return extraFlags(5); }
    Word extraSelection(unsigned index) const { return selection() + listOffset + listStride * index; }
    Word extraList(unsigned index) const { return extraSelection(index) + 4; }
    Word extraFlags(unsigned index) const { return extraList(index) + 2 * maxChoices; }

    void setOpponentLabels(win32::WinApplication* app, bool countsOnly) const
    {
        for (unsigned i = 0; i < opponentChoices; ++i) {
            auto label = std::to_string(i);
            if (!countsOnly)
                label += (i == 1 ? " Opponent / " : " Opponents / ") +
                    std::to_string(i + 1) + (i ? " Racers" : " Racer");
            put(app, text(opponentsTextBase + i), label);
        }
    }

    const Track* selected(win32::WinApplication* app) const
    {
        return at(app->getMemory<Word>(selection()));
    }

    const Track* at(unsigned row) const
    {
        return row < tracks.size() ? &tracks[row] : nullptr;
    }

    unsigned pages() const { return (tracks.size() + pageSize - 1) / pageSize; }

    void setTrackPage(win32::WinApplication* app, unsigned page)
    {
        trackPage = page;
        const unsigned first = page * pageSize;
        const unsigned count = std::min(pageSize, unsigned(tracks.size()) - first);
        for (unsigned i = 0; i < count; ++i) {
            app->getMemory<uint16_t>(list() + 2 * i) = trackBase + first + i;
            app->getMemory<uint16_t>(flags() + 2 * i) = 1;
        }
        app->getMemory<uint16_t>(list() + 2 * count) = 0;
    }

    void selectTrack(win32::WinApplication* app, unsigned row)
    {
        if (!at(row))
            return;
        const unsigned page = row / pageSize;
        if (page != trackPage)
            setTrackPage(app, page);
        app->getMemory<Word>(extraSelection(3)) = page;
        app->getMemory<Word>(trackCursor()) = row % pageSize;
        app->getMemory<Word>(selection()) = row;
    }

    void updateTrackSelection(win32::WinApplication* app, bool online = false)
    {
        if (trackPage == 0)
            app->getMemory<uint16_t>(flags() + 2 * 8) = online || app->getMemory<Word>(0x6fd2ac) != 0;
        const unsigned page = app->getMemory<Word>(extraSelection(3));
        const unsigned cursor = app->getMemory<Word>(trackCursor());
        if (page < pages() && page != trackPage)
            selectTrack(app, page * pageSize);
        else if (cursor < pageSize)
            selectTrack(app, trackPage * pageSize + cursor);
    }

    bool configuring = false;
    bool racing = false;
    bool conversion = false;
    bool civilianRequired = false;
    std::array<char, 0x20f0> previousConfig{};
    std::vector<char> previousRecords;
    std::array<unsigned, maxLocalRounds> rounds{};
    std::array<Word, 4> conditions{};
    unsigned editingRound = 0;
    unsigned roundCount = 1;
    unsigned raceTrack = 0;
    unsigned raceRound = 0;
    unsigned laps = 2;
    int prefetched = -1;
    int error = 0;
    bool roomEditing = false;
    bool roomDraftError = false;
    unsigned roomRound = 0;
    unsigned roomCount = 2;
    unsigned roomPreviousTrack = 0;
    std::array<unsigned, maxRoomRounds> roomDraft{};

private:
    static constexpr unsigned stride = 256;
    static constexpr unsigned textOffset = 8 + 4 * (capacity + 1);
    static constexpr unsigned listOffset = textOffset + stride * (opponentsTextBase + opponentChoices - textBase);
    static constexpr unsigned maxChoices = opponentChoices + 1;
    static constexpr unsigned listStride = 4 + 4 * maxChoices;

    static void put(win32::WinApplication* app, Word address, const std::string& value)
    {
        auto* dest = &app->getMemory<char>(address);
        std::memcpy(dest, value.c_str(), value.size() + 1);
    }

    win32::MemMap area_;
    std::vector<Track> tracks;
    unsigned trackPage = 0;
};

inline Menu& menu(win32::WinApplication* app)
{
    if (!Menu::active)
        app->allocateResource(new Menu(app));
    return *Menu::active;
}

inline bool text(win32::WinApplication* app, x86::CPU& cpu)
{
    const Word id = cpu.eax;
    const auto returnText = [&cpu](Word address) {
        cpu.eax = address;
        cpu.esp += 4; // Equivalent to the native RET at 0x4d185c.
        return true;
    };
    if ((id >= textBase && id < trackBase + capacity) ||
        (id >= roomTextBase && id < opponentsTextBase + opponentChoices))
        return returnText(menu(app).text(id));
    if (Menu::active && Menu::active->configuring && id >= 0x66 && id < 0x6e) {
        const auto& model = *Menu::active;
        const Word row = model.racing ? model.raceTrack : Word(app->getMemory<Word>(model.selection()));
        const auto* track = model.at(row);
        if (track && !track->id.empty() && id == 0x66 + track->profile)
            return returnText(model.text(trackBase + row));
    }
    if (const int projection = roomTrackProjection.load(std::memory_order_acquire);
        projection >= 0 && id == 0x66u + unsigned(projection >> 8))
        return returnText(menu(app).text(trackBase + originalCount + (projection & 255)));
    return false;
}

inline void fitRoomTrackCaption(win32::WinApplication* app, const x86::CPU& cpu)
{
    if (!addon_garage::equals(app, addon_garage::menuName(app), "mainmult") ||
        !win32::MemMap::containsRange(cpu.esp, 20))
        return;
    const unsigned presentation = roomPlanPresentation.load(std::memory_order_acquire);
    const unsigned planMode = presentation & 7;
    if (!planMode && roomSelectedTrack.load(std::memory_order_relaxed) < int(originalCount))
        return;
    constexpr Word captionCapacity = 128;
    const Word output = app->getMemory<Word>(cpu.esp);
    if (!win32::MemMap::containsRange(output, captionCapacity))
        return;
    auto* text = &app->getMemory<char>(output);
    const char* end = static_cast<const char*>(std::memchr(text, 0, captionCapacity));
    if (!end)
        return;
    std::string caption(text, size_t(end - text));
    if (planMode) {
        const auto* first = menu(app).at((presentation >> 11) & 63);
        const unsigned count = (presentation >> 3) & 15;
        if (!first || !count)
            return;
        if (planMode == conversionMode) {
            const unsigned laps = presentation >> 17;
            caption = first->name.substr(0, 100) + (laps ? " (" + std::to_string(laps) + " Laps)" : " (Auto Laps)");
        } else {
            caption = first->name.substr(0, 100) + " (" + std::to_string(count) +
                (count == 1 ? " Round)" : " Rounds)");
        }
    }
    const auto suffix = caption.rfind(" (");
    if (suffix == std::string::npos)
        return;

    // Location begins at x=152 in the 640-wide native layout. The roster's
    // frame starts around x=315. Leave space between the text and that frame.
    constexpr int available = 150;
    constexpr Word fontAddress = 0x664650;
    const Word previousFont = app->getMemory<Word>(fontAddress);
    const auto& scratch = addon_garage::menu(app);
    const auto width = [&](std::string_view value) {
        auto measure = cpu;
        measure.eax = scratch.scratch(app, value);
        measure.edx = 0x12; // EA menu value font
        measure.esp -= 4;
        app->dynamic_call(0x452020, measure);
        return int(measure.eax);
    };
    std::string fitted = caption;
    if (width(caption) > available) {
        const auto laps = caption.substr(suffix);
        size_t min = 0, max = suffix;
        while (min < max) {
            const auto length = (min + max + 1) / 2;
            if (width(caption.substr(0, length) + "..." + laps) <= available)
                min = length;
            else
                max = length - 1;
        }
        fitted = caption.substr(0, min) + "..." + laps;
    }
    if (fitted.size() < captionCapacity)
        std::memcpy(text, fitted.c_str(), fitted.size() + 1);
    app->getMemory<Word>(fontAddress) = previousFont;
}

inline bool list(win32::WinApplication* app, x86::CPU& cpu, addon_garage::List kind)
{
    if (addon_garage::equals(app, cpu.eax, "multracetype") &&
        addon_garage::equals(app, addon_garage::menuName(app), "mainmult")) {
        auto& model = menu(app);
        // EA's list registry uses 20-byte entries: name, labels, flags,
        // colours, selected index. Extend only the six native mode labels.
        constexpr Word registry = 0x5563e8;
        for (unsigned i = 0; i < 256; ++i) {
            const Word entry = registry + 20 * i;
            if (!win32::MemMap::containsRange(entry, 20)) break;
            const Word name = app->getMemory<Word>(entry);
            if (!name) break;
            if (!addon_garage::equals(app, name, "multracetype")) continue;
            const Word nativeLabels = app->getMemory<Word>(entry + 4);
            const Word nativeFlags = app->getMemory<Word>(entry + 8);
            if (!win32::MemMap::containsRange(nativeLabels, 14) ||
                !win32::MemMap::containsRange(nativeFlags, 12) ||
                app->getMemory<uint16_t>(nativeLabels + 12) != 0) break;
            for (unsigned row = 0; row < 6; ++row) {
                app->getMemory<uint16_t>(model.roomRaceList() + 2 * row) =
                    app->getMemory<uint16_t>(nativeLabels + 2 * row);
                app->getMemory<uint16_t>(model.roomRaceFlags() + 2 * row) =
                    app->getMemory<uint16_t>(nativeFlags + 2 * row);
            }
            app->getMemory<uint16_t>(model.roomRaceList() + 12) = roomModeLabelId;
            app->getMemory<uint16_t>(model.roomRaceFlags() + 12) = roomEditorEligible ? 1 : 0;
            if constexpr (roomConversionAvailable) {
                app->getMemory<uint16_t>(model.roomRaceList() + 14) = conversionLabelId;
                app->getMemory<uint16_t>(model.roomRaceFlags() + 14) = roomEditorEligible ? 1 : 0;
            }
            app->getMemory<uint16_t>(model.roomRaceList() + (roomConversionAvailable ? 16 : 14)) = 0;
            if (kind == addon_garage::List::Labels) {
                if (!win32::MemMap::containsRange(cpu.edx, 4)) break;
                app->getMemory<Word>(cpu.edx) = model.extraSelection(5);
                cpu.eax = model.roomRaceList();
            } else {
                cpu.eax = kind == addon_garage::List::Enabled ? model.roomRaceFlags() : 0;
            }
            cpu.esp += 4;
            return true;
        }
        return false;
    }
    unsigned extra = 0;
    const bool selectingTrack = addon_garage::equals(app, cpu.eax, "csttracks");
    if (addon_garage::equals(app, cpu.eax, "cstround"))
        extra = 1;
    else if (addon_garage::equals(app, cpu.eax, "cstcount"))
        extra = 2;
    else if (addon_garage::equals(app, cpu.eax, "cstpages"))
        extra = 3;
    else if (addon_garage::equals(app, cpu.eax, "cstroommode"))
        extra = 4;
    else if (addon_garage::equals(app, cpu.eax, "csttraffic"))
        extra = 6;
    else if (addon_garage::equals(app, cpu.eax, "cstopponents"))
        extra = 7;
    else if (!selectingTrack && !addon_garage::equals(app, cpu.eax, "cstmodes"))
        return false;
    auto& model = menu(app);
    if (kind == addon_garage::List::Labels) {
        if (!win32::MemMap::containsRange(cpu.edx, 4))
            return false;
        app->getMemory<Word>(cpu.edx) = selectingTrack ? model.trackCursor() : model.extraSelection(extra);
        cpu.eax = selectingTrack ? model.list() : model.extraList(extra);
    } else {
        cpu.eax = kind == addon_garage::List::Enabled
            ? (selectingTrack ? model.flags() : model.extraFlags(extra)) : 0;
    }
    cpu.esp += 4; // The intercepted native list functions also use a plain RET.
    return true;
}

inline bool configuring() { return Menu::active && Menu::active->configuring; }

inline constexpr Word nativeLapSelection = 0x6fd4b0;
inline constexpr Word tournamentDefaultLapSelection = 1; // Four laps in EA's list.

inline bool useNativeTournamentLapDefault(win32::WinApplication* app)
{
    return !configuring() || Menu::active->racing ||
        app->getMemory<Word>(0x6fd3b0) > 1;
}

inline unsigned minimumLocalOpponents(win32::WinApplication* app, Word mode, bool conversion)
{
    if (mode == 1 || conversion)
        return 1;
    if (mode != 3)
        return 0;
    const Word modelId = app->getMemory<Word>(0x6fd2bc);
    const Word record = modelId < car_catalogue::capacity ?
        Word(app->getMemory<Word>(car_catalogue::cache + 4 * modelId)) : 0;
    // A human interceptor needs at least one civilian target.
    return record && win32::MemMap::containsRange(record, 0x384) &&
        (app->getMemory<Word>(record + 0x380) & 0x10) ? 1 : 0;
}

inline std::optional<unsigned> raceTrafficLevel(win32::WinApplication* app)
{
    if (!configuring() || !Menu::active->racing)
        return std::nullopt;
    const auto& model = *Menu::active;
    unsigned trackRow = model.raceTrack;
    const Word mode = app->getMemory<Word>(0x6fd3b8);
    if (mode == 1 || mode == 2) {
        // EA constructs each championship grid before configureRace activates
        // the new track. Check traffic support against this round's track.
        const unsigned current = app->getMemory<uint16_t>(mode == 1 ? 0x6fd40c : 0x6fd3bc);
        if (current >= model.roundCount)
            return std::nullopt;
        trackRow = model.rounds[current];
    }
    const auto* track = model.at(trackRow);
    if (!track)
        return std::nullopt;
    const unsigned selected = app->getMemory<Word>(model.extraSelection(6));
    if (selected >= trafficLabels.size())
        return std::nullopt;
    return (track->variants & 16) ? selected : 0;
}

inline std::optional<unsigned> raceOpponentCount(win32::WinApplication* app)
{
    if (!configuring() || !Menu::active->racing)
        return std::nullopt;
    const auto& model = *Menu::active;
    if (app->getMemory<Word>(0x6fd3b8) == 2)
        return model.roundCount;
    const unsigned selected = app->getMemory<Word>(model.extraSelection(7));
    return selected < opponentChoices ? std::optional<unsigned>(selected) : std::nullopt;
}

inline void setSingleRaceRivals(win32::WinApplication* app)
{
    if (app->getMemory<Word>(0x6fd3b0) <= 1 && app->getMemory<Word>(0x6fd3b8) == 0)
        if (const auto count = raceOpponentCount(app)) {
            app->getMemory<Word>(0x6fd520) = *count;
        }
}

inline void setKnockoutGridSize(win32::WinApplication* app, x86::CPU& cpu)
{
    if (app->getMemory<Word>(0x6fd3b0) <= 1 && app->getMemory<Word>(0x6fd3b8) == 2)
        if (const auto count = raceOpponentCount(app))
            cpu.edi = *count + 1;
}

inline void setTournamentGridSize(win32::WinApplication* app, x86::CPU& cpu)
{
    if (app->getMemory<Word>(0x6fd3b0) <= 1 && app->getMemory<Word>(0x6fd3b8) == 1)
        if (const auto count = raceOpponentCount(app))
            cpu.esi = *count + 1;
}

inline uint16_t tournamentPoints(win32::WinApplication* app, unsigned position)
{
    // The PE contains eight point values; the following words are unrelated
    // code/data. Preserve EA's original top-eight table and give lower places
    // zero, as the existing custom IPX Tournament does.
    if (configuring() && Menu::active->racing && app->getMemory<Word>(0x6fd3b8) == 1 &&
        position >= 8)
        return 0;
    return app->getMemory<uint16_t>(0x454f10 + position * 2);
}

inline Word tournamentTrackLabel(win32::WinApplication* app, unsigned roundIndex)
{
    // This separate EA result-caption path also indexes its eight-track
    // Tournament schedule. Use the selected local round before that read.
    if (configuring() && Menu::active->racing && app->getMemory<Word>(0x6fd3b8) == 1) {
        if (roundIndex >= Menu::active->roundCount)
            return 8; // EA's existing non-track caption path.
        const auto* track = Menu::active->at(Menu::active->rounds[roundIndex]);
        return track ? track->profile : 8;
    }
    return app->getMemory<Word>(0x55d004 + roundIndex * 4);
}

inline int artworkIndex(win32::WinApplication* app)
{
    int row = -1;
    if (configuring() && !Menu::active->racing)
        row = int(Word(app->getMemory<Word>(Menu::active->selection())));
    else if (app->getMemory<Word>(0x6fd3b0) == 4 && app->getMemory<Word>(0x7a22e0) == 3)
        row = roomSelectedTrack.load(std::memory_order_relaxed);
    if (row < int(originalCount) || !menu(app).at(unsigned(row))) return -1;
    const unsigned index = unsigned(row) - originalCount;
    return stagedArtwork[index].load(std::memory_order_acquire) & selectionArt ? int(index) : -1;
}

inline Word artworkKey(win32::WinApplication* app, Word profile)
{
    const int index = artworkIndex(app);
    return index >= 0 ? capacity + unsigned(index) : profile;
}

inline void selectArtwork(win32::WinApplication* app, Word object)
{
    const int index = artworkIndex(app);
    if (index < 0 || !win32::MemMap::containsRange(object, 0xbc))
        return;
    // sub_467c00 formats the archive name at the pointer from WOBJ + 0xb8.
    // The global at 0x7a31b4 is its directory prefix, shared with other loads.
    const Word destination = app->getMemory<Word>(object + 0xb8);
    char path[64];
    if (!win32::MemMap::containsRange(destination, sizeof(path)))
        return;
    std::snprintf(path, sizeof(path), ".\\fedata\\art\\track\\custom%02u.viv", unsigned(index));
    std::memcpy(&app->getMemory<char>(destination), path, std::strlen(path) + 1);
    NFS_DIAGNOSTIC(std::printf("[custom-event-artwork] addon=%u\n", unsigned(index)));
}

inline bool customResults() { return configuring() || isolatedRoomResults.load(std::memory_order_acquire); }

inline bool localConversionRace()
{
    return configuring() && Menu::active->racing && Menu::active->conversion;
}

inline unsigned round(win32::WinApplication* app, Word mode)
{
    return app->getMemory<uint16_t>(mode == 1 ? 0x6fd40c : 0x6fd3bc);
}

// A negative result leaves EA's original comparison in charge.
inline int roundEnds(win32::WinApplication* app, Word mode, unsigned remaining = 0)
{
    if (!configuring() || !Menu::active->racing || Word(app->getMemory<Word>(0x6fd3b8)) != mode)
        return -1;
    return Menu::active->raceRound + remaining + 1 >= Menu::active->roundCount;
}

inline void boundNativeRoundLookup(win32::WinApplication* app, x86::CPU& cpu, Word mode)
{
    if (configuring() && Menu::active->racing && app->getMemory<Word>(0x6fd3b8) == mode &&
        Word(cpu.eax) >= (mode == 2 ? 7u : 8u))
        cpu.eax = 0;
}

inline void activateTrack(Menu& model, unsigned row)
{
    const Track& track = *model.at(row);
    model.raceTrack = row;
    const int projection = row < originalCount ? -1 : int(track.profile * 256 + row - originalCount);
    activeTrackProjection.store(projection, std::memory_order_release);
}

inline void prepareRoomRecords(win32::WinApplication* app)
{
    if ((roomTrackProjection.load(std::memory_order_acquire) >= 0 ||
         roomSeriesActive.load(std::memory_order_acquire) ||
         (roomConversionAvailable && (roomPlanPresentation.load(std::memory_order_acquire) & 7) == conversionMode)) &&
        !isolatedRoomResults.load(std::memory_order_relaxed)) {
        beginRecords(app, roomRecords);
#ifdef __EMSCRIPTEN__
        MAIN_THREAD_EM_ASM({ Module.nfsCustomTracks?.openProfile(); });
#endif
        isolatedRoomResults.store(true, std::memory_order_release);
#if NFS_DIAGNOSTICS
        roomSummarySites = 0;
#endif
        NFS_DIAGNOSTIC(std::puts("[custom-event-room-records] opened isolated native records"));
    }
}

inline void configureRace(win32::WinApplication* app)
{
    prepareRoomRecords(app);
    if (!configuring() || !Menu::active->racing)
        return;
    auto& model = *Menu::active;
    const Word mode = app->getMemory<Word>(0x6fd3b8);
    if (mode != 1 && mode != 2)
        return;
    const unsigned current = round(app, mode);
    if (current >= model.roundCount)
        return;
    if (model.raceRound != current) {
        resetLiveRecords(app);
#ifdef __EMSCRIPTEN__
        MAIN_THREAD_EM_ASM({ Module.nfsCustomTracks?.resetRecords(); });
#endif
    }
    const unsigned row = model.rounds[current];
    model.raceRound = current;
    activateTrack(model, row);
    app->getMemory<Word>(0x6fd4ac) = model.at(row)->profile;
    for (unsigned i = 0; i < model.conditions.size(); ++i)
        app->getMemory<Word>(0x6fd4c0 + 4 * i) = model.conditions[i];
    app->getMemory<Word>(0x6fd4b4) = model.laps;
}

inline void selectRoundTrack(win32::WinApplication* app, x86::CPU& cpu, Word mode)
{
    if (!configuring() || !Menu::active->racing)
        return;
    auto& model = *Menu::active;
    const unsigned current = round(app, mode);
    if (current < model.roundCount)
        cpu.eax = model.at(model.rounds[current])->profile;
}

inline void syncRounds(win32::WinApplication* app, Menu& model, Word mode, bool trackPage)
{
    const unsigned minimum = mode == 2 ? 1 : 2;
    const unsigned choices = maxLocalRounds - minimum + 1;
    const unsigned count = std::min(choices - 1, Word(app->getMemory<Word>(model.extraSelection(2))));
    app->getMemory<Word>(model.extraSelection(2)) = count;
    for (unsigned i = 0; i < choices; ++i)
        app->getMemory<uint16_t>(model.extraList(2) + 2 * i) = roundLabel(minimum + i);
    app->getMemory<uint16_t>(model.extraList(2) + 2 * choices) = 0;
    model.roundCount = mode == 1 || mode == 2 ? count + minimum : 1;
    if (mode == 2)
        app->getMemory<Word>(model.extraSelection(7)) = model.roundCount;
    auto selection = app->getMemory<Word>(model.extraSelection(1));
    const auto next = std::min(unsigned(selection), model.roundCount - 1);
    const auto row = Word(app->getMemory<Word>(model.selection()));
    if (model.at(row))
        model.rounds[model.editingRound] = row;
    if (model.editingRound != next) {
        model.selectTrack(app, model.rounds[next]);
        model.editingRound = next;
    }
    selection = next;
    for (unsigned i = 0; i < model.roundCount; ++i)
        app->getMemory<uint16_t>(model.extraList(1) + 2 * i) = roundLabel(i + 1);
    app->getMemory<uint16_t>(model.extraList(1) + 2 * model.roundCount) = 0;

    if (!trackPage)
        return;
    const Word descriptor = app->getMemory<Word>(0x559230);
    for (unsigned i = app->getMemory<uint16_t>(descriptor + 0x18); i < 2000; ++i) {
        const Word widget = 0x604ee0 + i * 188;
        if (!app->getMemory<Word>(widget))
            break;
        const Word link = app->getMemory<Word>(widget + 0x10);
        const bool countWidget = addon_garage::equals(app, link, "cstcount");
        const bool pageWidget = addon_garage::equals(app, link, "cstpagedrop");
        if (!pageWidget && !countWidget && !addon_garage::equals(app, link, "cstround"))
            continue;
        auto flags = app->getMemory<uint8_t>(widget + 5);
        if (pageWidget ? model.pages() > 1 : (mode == 1 || mode == 2))
            flags &= ~0x10;
        else
            flags |= 0x10;
    }
}

inline void render(win32::WinApplication* app, x86::CPU& cpu)
{
    if (configuring() && (Menu::active->error || Menu::active->civilianRequired)) {
        const Word page = addon_garage::menuName(app);
        if (addon_garage::equals(app, page, "cstmain") || addon_garage::equals(app, page, "cstloc") ||
            addon_garage::equals(app, page, "cstopp"))
            addon_garage::Draw(app, cpu, addon_garage::menu(app))
                .line(Menu::active->civilianRequired ? roomLabels[12] :
                      Menu::active->error == 6 ? "Select at least one opponent" : labels[Menu::active->error],
                      210, 403, addon_garage::yellow);
    }
    if (configuring() && !Menu::active->racing && !Menu::active->error &&
        !Menu::active->civilianRequired &&
        app->getMemory<Word>(Menu::active->extraSelection(6)) != 0) {
        const Word page = addon_garage::menuName(app);
        unsigned unavailable = 0;
        for (unsigned i = 0; i < Menu::active->roundCount; ++i) {
            const auto* track = Menu::active->at(Menu::active->rounds[i]);
            unavailable += track && !(track->variants & 16);
        }
        if (unavailable && (addon_garage::equals(app, page, "cstmain") ||
                            addon_garage::equals(app, page, "cstloc") ||
                            addon_garage::equals(app, page, "cstopp")))
            addon_garage::Draw(app, cpu, addon_garage::menu(app))
                .line("Traffic Off on " + std::to_string(unavailable) +
                      (unavailable == 1 ? " unsupported round" : " unsupported rounds"),
                      210, 403, addon_garage::yellow);
    }
    if (Menu::active && Menu::active->roomEditing) {
        const auto& model = *Menu::active;
        const addon_garage::Draw draw(app, cpu, addon_garage::menu(app));
        draw.panel(315, 223, 287, 20 + 11 * model.roomCount);
        for (unsigned i = 0; i < model.roomCount; ++i) {
            const auto* track = model.at(model.roomDraft[i]);
            if (!track)
                continue;
            const auto row = std::to_string(i + 1) + ". " + track->name;
            draw.line(draw.clipped(row, 267), 325, 231 + 11 * i,
                      i == model.roomRound ? addon_garage::yellow : addon_garage::blue);
        }
        if (model.roomDraftError)
            draw.line(roomLabels[8], 328, 415, addon_garage::yellow);
    }
}

inline void configureRoomDraft(win32::WinApplication* app, Menu& model)
{
    const auto mode = app->getMemory<Word>(model.extraSelection(4));
    const auto number = [](unsigned round) { return uint16_t(round <= maxRounds ? textBase + 10 + round :
        roomTextBase + round - maxRounds - 1); };
    if (roomConversionAvailable && mode == 2) {
        model.updateTrackSelection(app, true);
        model.roomDraft[0] = app->getMemory<Word>(model.selection());
        model.roomRound = 0;
        model.roomCount = 1;
        app->getMemory<Word>(model.extraSelection(1)) = 0;
        app->getMemory<uint16_t>(model.extraList(1)) = number(1);
        app->getMemory<uint16_t>(model.extraList(1) + 2) = 0;
        app->getMemory<uint16_t>(model.extraList(2)) = roomTextBase + 14;
        for (unsigned laps = 1; laps <= maxRounds; ++laps)
            app->getMemory<uint16_t>(model.extraList(2) + 2 * laps) = number(laps);
        app->getMemory<uint16_t>(model.extraList(2) + 2 * (maxRounds + 1)) = 0;
        if (app->getMemory<Word>(model.extraSelection(2)) > maxRounds)
            app->getMemory<Word>(model.extraSelection(2)) = 0;
        return;
    }
    const bool knockout = mode == 1;
    const unsigned minimum = knockout ? 1 : 2;
    const unsigned maximum = knockout ? maxRoomRounds : maxRounds;
    auto count = app->getMemory<Word>(model.extraSelection(2));
    if (count + minimum > maximum)
        count = maximum - minimum;
    model.roomCount = count + minimum;
    for (unsigned i = minimum; i <= maximum; ++i)
        app->getMemory<uint16_t>(model.extraList(2) + 2 * (i - minimum)) = number(i);
    app->getMemory<uint16_t>(model.extraList(2) + 2 * (maximum - minimum + 1)) = 0;
    const unsigned next = std::min(Word(app->getMemory<Word>(model.extraSelection(1))), model.roomCount - 1);
    model.updateTrackSelection(app, true);
    model.roomDraft[model.roomRound] = app->getMemory<Word>(model.selection());
    if (model.roomRound != next) {
        model.roomRound = next;
        model.selectTrack(app, model.roomDraft[next]);
    }
    app->getMemory<Word>(model.extraSelection(1)) = next;
    app->getMemory<Word>(model.extraSelection(2)) = count;
    for (unsigned i = 0; i < model.roomCount; ++i)
        app->getMemory<uint16_t>(model.extraList(1) + 2 * i) = number(i + 1);
    app->getMemory<uint16_t>(model.extraList(1) + 2 * model.roomCount) = 0;
}

inline void drawRoomLapsLabel(win32::WinApplication* app, Word widget, Word label) {
    constexpr char laps[] = "Laps";
    if (roomConversionAvailable && Menu::active && Menu::active->roomEditing &&
        app->getMemory<Word>(Menu::active->extraSelection(4)) == 2 &&
        win32::MemMap::containsRange(widget, 0x14) && win32::MemMap::containsRange(label, sizeof(laps)) &&
        addon_garage::equals(app, app->getMemory<Word>(widget + 0x10), "cstcount"))
        std::memcpy(&app->getMemory<char>(label), laps, sizeof(laps));
}

inline bool roomEditorTransition(win32::WinApplication* app, bool eligible)
{
    const Word page = addon_garage::menuName(app);
    const bool lobby = addon_garage::equals(app, page, "mainmult");
    if (roomEditorRequested && lobby && eligible) {
        roomEditorRequested = false;
        const Word descriptor = app->getMemory<Word>(0x559230);
        if (!win32::MemMap::containsRange(descriptor, 0x1e)) return false;
        const unsigned first = app->getMemory<uint16_t>(descriptor + 0x18);
        for (unsigned i = first; i < 2000; ++i) {
            const Word widget = 0x604ee0 + i * 188;
            if (!win32::MemMap::containsRange(widget, 0x44) || !app->getMemory<Word>(widget)) break;
            if (!addon_garage::equals(app, app->getMemory<Word>(widget + 0x10), "cstroom")) continue;
            if (!addon_garage::equals(app, app->getMemory<Word>(widget + 0x40), "ipxevnt")) break;
            app->getMemory<uint16_t>(descriptor + 0x1a) = i - first;
            return true;
        }
    }
    if (!lobby) roomEditorRequested = false;
    return false;
}

inline bool roomModeDestination(Word destination)
{
    return Menu::active && destination == Menu::active->extraSelection(5);
}

inline void roomEditorFrame(win32::WinApplication* app, bool eligible)
{
    const Word page = addon_garage::menuName(app);
    const bool editor = addon_garage::equals(app, page, "ipxevnt");
    const bool lobby = addon_garage::equals(app, page, "mainmult");
    roomEditorEligible = lobby && eligible;
    const unsigned presentation = roomPlanPresentation.load(std::memory_order_acquire);
    const unsigned planMode = presentation & 7;
    if (lobby) {
        auto& model = menu(app);
        const unsigned native = app->getMemory<Word>(0x5556d8);
        const char* custom = planMode == 1 ? "Custom Tournament" :
            planMode == conversionMode ? roomLabels[11] : "Custom Knockout";
        const char* heading = planMode ? custom :
            (native < roomNativeModeLabels.size() ? roomNativeModeLabels[native] : roomNativeModeLabels[0]);
        for (const auto [id, value] : {std::pair{roomHeaderId, heading},
                                        std::pair{roomModeLabelId, planMode && planMode != conversionMode ? custom : "Custom Event"}})
            std::memcpy(&app->getMemory<char>(model.text(id)), value, std::strlen(value) + 1);
        app->getMemory<Word>(model.extraSelection(5)) = planMode == conversionMode ? 7 : planMode ? 6 : native;
    }
    if (editor && eligible) {
        auto& model = menu(app);
        if (!model.roomEditing) {
            const auto published = roomSelectedTrack.load(std::memory_order_relaxed);
            const unsigned track = published >= 0 ? Word(published) : Word(app->getMemory<Word>(0x6fd4ac));
            model.roomPreviousTrack = app->getMemory<Word>(model.selection());
            model.roomDraft.fill(track);
            unsigned restored = 0;
#ifdef __EMSCRIPTEN__
            const unsigned count = (presentation >> 3) & 15;
            if ((planMode == 1 && count >= 2 && count <= maxRounds) ||
                (planMode == 2 && count >= 1 && count <= maxRoomRounds) ||
                (planMode == conversionMode && count == 1)) {
                restored = count;
                for (unsigned i = 0; i < count; ++i) {
                    const int row = MAIN_THREAD_EM_ASM_INT({
                        const draft = Module.nfsRoomTracks?.draft();
                        return draft?.mode === $1 && draft.rows.length === $2 ? draft.rows[$0] ?? -1 : -1;
                    }, i, planMode, count);
                    if (row < 0 || !model.at(unsigned(row))) { restored = 0; break; }
                    model.roomDraft[i] = unsigned(row);
                }
            }
#endif
            model.selectTrack(app, model.roomDraft[0]);
            model.roomRound = 0;
            model.roomDraftError = false;
            model.roomEditing = true;
            app->getMemory<Word>(model.extraSelection(1)) = 0;
            const bool selectConversion = roomConversionAvailable && (openConversionEditor || planMode == conversionMode);
            openConversionEditor = false;
            app->getMemory<Word>(model.extraSelection(2)) = selectConversion ? presentation >> 17 :
                restored ? restored - (planMode == 2 ? 1 : 2) : 0;
            app->getMemory<Word>(model.extraSelection(4)) = selectConversion ? 2 : restored && planMode == 2 ? 1 : 0;
        }
        configureRoomDraft(app, model);
    } else if (Menu::active && Menu::active->roomEditing) {
        auto& model = *Menu::active;
        model.roomEditing = false;
        model.selectTrack(app, model.roomPreviousTrack);
        // The local Tournament keeps its original 2..8 choices.
        for (unsigned i = 0; i < maxRounds - 1; ++i)
            app->getMemory<uint16_t>(model.extraList(2) + 2 * i) = textBase + 12 + i;
        app->getMemory<uint16_t>(model.extraList(2) + 2 * (maxRounds - 1)) = 0;
        for (unsigned list : {1u, 2u})
            app->getMemory<Word>(model.extraSelection(list)) = 0;
    }
    if (!lobby && !editor)
        return;
    const Word descriptor = app->getMemory<Word>(0x559230);
    for (unsigned i = app->getMemory<uint16_t>(descriptor + 0x18); i < 2000; ++i) {
        const Word widget = 0x604ee0 + i * 188;
        if (!app->getMemory<Word>(widget))
            break;
        const Word link = app->getMemory<Word>(widget + 0x10);
        if (lobby && addon_garage::equals(app, link, "cstroom")) {
            app->getMemory<uint8_t>(widget + 5) |= 0x10;
            continue;
        }
        if (editor && addon_garage::equals(app, link, "cstpagedrop") && Menu::active) {
            auto flags = app->getMemory<uint8_t>(widget + 5);
            flags = Menu::active->pages() > 1 ? (flags & ~0x10) : (flags | 0x10);
            app->getMemory<uint8_t>(widget + 5) = flags;
        }
        if (editor && roomConversionAvailable && addon_garage::equals(app, link, "cstround")) {
            const auto flags = uint8_t(app->getMemory<uint8_t>(widget + 5));
            app->getMemory<uint8_t>(widget + 5) =
                app->getMemory<Word>(menu(app).extraSelection(4)) == 2 ? flags | 0x10 : flags & ~0x10;
        }
    }
}

inline bool roomEditorAction(win32::WinApplication* app, x86::CPU& cpu, bool eligible)
{
    if (cpu.bx != 13 || !win32::MemMap::containsRange(cpu.eax, 0x68))
        return false;
    const Word link = app->getMemory<Word>(cpu.eax + 0x10);
    const Word target = app->getMemory<Word>(cpu.eax + 0x40);
    const Word page = addon_garage::menuName(app);
    const bool apply = addon_garage::equals(app, page, "ipxevnt") &&
        addon_garage::equals(app, link, "cstapply") && addon_garage::equals(app, target, "mainmult");
    if (!apply)
        return false;
    if (eligible && apply && Menu::active && Menu::active->roomEditing) {
        auto& model = *Menu::active;
        configureRoomDraft(app, model);
        const unsigned type = app->getMemory<Word>(model.extraSelection(4));
        const unsigned mode = roomConversionAvailable && type == 2 ? conversionMode : type == 1 ? 2 : 1;
        const unsigned laps = mode == conversionMode ? Word(app->getMemory<Word>(model.extraSelection(2))) : 0;
        const unsigned native = app->getMemory<Word>(0x6fd3b8);
        unsigned variants = 0;
        for (unsigned bit = 0; bit < 4; ++bit)
            if (app->getMemory<Word>(0x6fd4c0 + 4 * bit)) variants |= 1u << bit;
        std::string tracks = "[";
        for (unsigned i = 0; i < model.roomCount; ++i) {
            if (i) tracks += ',';
            tracks += std::to_string(model.roomDraft[i]);
        }
        tracks += ']';
#ifdef __EMSCRIPTEN__
        if (MAIN_THREAD_EM_ASM_INT({
                return Module.saveNativeRoomEvent?.($0, $1, JSON.parse(UTF8ToString($2)), $3, $4) ? 1 : 0;
            }, mode, variants, tracks.c_str(), laps, native))
            return false; // EA still handles the selected button's native nextmenu.
#endif
        model.roomDraftError = true;
    }
    cpu.eax = 0;
    cpu.esp += 4; // No native frontend action for an unavailable button.
    return true;
}

inline void frame(win32::WinApplication* app, x86::CPU& cpu)
{
    const Word page = addon_garage::menuName(app);
    const bool setup = addon_garage::equals(app, page, "setup") || addon_garage::equals(app, page, "setux");
    if (isolatedRoomResults.load(std::memory_order_acquire) &&
        (addon_garage::equals(app, page, "mainmult") || setup ||
         addon_garage::equals(app, page, "main") || addon_garage::equals(app, page, "connect"))) {
        restoreRecords(app, cpu, roomRecords, isolatedRoomResults);
    }
    const bool trackPage = addon_garage::equals(app, page, "cstloc");
    const bool opponentPage = addon_garage::equals(app, page, "cstopp");
    if (addon_garage::equals(app, page, "cstmain") || trackPage || opponentPage) {
        auto& model = menu(app);
        if (!model.configuring) {
            std::memcpy(model.previousConfig.data(), &app->getMemory<char>(0x6fbb40), model.previousConfig.size());
            beginRecords(app, model.previousRecords);
#ifdef __EMSCRIPTEN__
            MAIN_THREAD_EM_ASM({ Module.nfsCustomTracks?.openProfile(); });
#endif
            isolatedResults.store(true, std::memory_order_release);
            model.configuring = true;
            model.error = 0;
            model.civilianRequired = false;
            app->getMemory<Word>(model.extraSelection(6)) = app->getMemory<Word>(0x6fd4e8) ? 0 : 1;
            const unsigned nativeNumber = app->getMemory<Word>(0x6fd4d0);
            app->getMemory<Word>(model.extraSelection(7)) = nativeNumber == 0 ? 0 : nativeNumber == 1 ? 1 : 7;
            for (unsigned i = 0; i < maxLocalRounds; ++i)
                model.rounds[i] = i % (originalCount - 1);
        }
        if (!model.racing) {
            model.updateTrackSelection(app);
            const Word mode = app->getMemory<Word>(model.modeSelection());
            const bool conversion = localConversionAvailable && mode == conversionMode;
            if (!conversion && mode >= nativeModes.size())
                return;
            if (model.conversion != conversion) {
                model.civilianRequired = false;
                model.setOpponentLabels(app, conversion);
#if NFS_CONVERSION_LOCAL_TRIAL
                if (conversion) app->getMemory<Word>(0x6fd4b4) = ::conversion::defaultLaps(2);
#endif
            }
            model.conversion = conversion;
            const Word native = conversion ? 3 : nativeModes[mode];
            if (native == 1 && app->getMemory<Word>(0x6fd3b8) != native)
                app->getMemory<Word>(nativeLapSelection) = tournamentDefaultLapSelection;
            app->getMemory<Word>(0x6fd3b8) = native;
            syncRounds(app, model, native, trackPage);
            const unsigned minimum = minimumLocalOpponents(app, native, conversion);
            auto opponents = app->getMemory<Word>(model.extraSelection(7));
            if (opponents < minimum)
                opponents = minimum;
            if (opponentPage) {
                for (unsigned choice = 0; choice < opponentChoices; ++choice)
                    app->getMemory<uint16_t>(model.extraFlags(7) + 2 * choice) =
                        native == 2 ? choice == model.roundCount : choice >= minimum;
                const Word descriptor = app->getMemory<Word>(0x559230);
                if (win32::MemMap::containsRange(descriptor, 0x1a)) {
                    for (unsigned i = app->getMemory<uint16_t>(descriptor + 0x18); i < 2000; ++i) {
                        const Word widget = 0x604ee0 + i * 188;
                        if (!win32::MemMap::containsRange(widget, 0x14) || !app->getMemory<Word>(widget)) break;
                        if (!addon_garage::equals(app, app->getMemory<Word>(widget + 0x10), "cstopponents")) continue;
                        // Keep EA's Number row visible so Knockout shows its
                        // calculated grid.
                        app->getMemory<uint8_t>(widget + 5) &= ~0x10;
                    }
                }
            }
            const auto* track = model.selected(app);
            if (track)
                app->getMemory<Word>(0x6fd4ac) = track->profile;
#ifdef __EMSCRIPTEN__
            const int index = track && !track->id.empty() ? int(Word(app->getMemory<Word>(model.selection()))) -
                int(originalCount) : -1;
            if (index != model.prefetched) {
                model.prefetched = index;
                MAIN_THREAD_EM_ASM({
                    const tracks = Module.nfsCustomTracks;
                    tracks?.retain($0 < 0 ? [] : [$0]);
                    if ($0 >= 0) tracks?.prepare($0);
                }, index);
            }
#endif
        }
    } else if (configuring() && (setup || addon_garage::equals(app, page, "main"))) {
        auto& model = *Menu::active;
        model.configuring = model.racing = false;
        std::memcpy(&app->getMemory<char>(0x6fbb40), model.previousConfig.data(), model.previousConfig.size());
        restoreRecords(app, cpu, model.previousRecords, isolatedResults);
        activeTrackProjection.store(-1, std::memory_order_release);
        model.prefetched = -1;
#ifdef __EMSCRIPTEN__
        MAIN_THREAD_EM_ASM({ Module.nfsCustomTracks?.clear(); });
#endif
    }
}

inline bool acceptRace(win32::WinApplication* app, Word action)
{
    // EA's racenow callback returns 6 for the local Loading transition.
    if (!configuring() || action != 6)
        return true;
    auto& model = *Menu::active;
    if (model.racing)
        return true;
    const Word mode = app->getMemory<Word>(0x6fd3b8);
    if (mode > 3)
        return false;
    if (model.conversion) {
        const Word modelId = app->getMemory<Word>(0x6fd2bc);
        const Word record = modelId < car_catalogue::capacity ?
            Word(app->getMemory<Word>(car_catalogue::cache + 4 * modelId)) : 0;
        model.civilianRequired = !record || !win32::MemMap::containsRange(record, 0x384) ||
            (app->getMemory<Word>(record + 0x380) & 0x10);
        if (model.civilianRequired) return false;
    }
    model.updateTrackSelection(app);
    syncRounds(app, model, mode, false);
    const unsigned rivals = app->getMemory<Word>(model.extraSelection(7));
    if (rivals >= opponentChoices || rivals < minimumLocalOpponents(app, mode, model.conversion)) {
        model.error = 6;
        return false;
    }
    if (app->getMemory<Word>(model.extraSelection(6)) >= trafficLabels.size()) {
        model.error = 4;
        return false;
    }
    // Traffic support is evaluated separately per round. An incompatible
    // circuit retains the requested level for later rounds but runs Off.
    unsigned required = mode == 3 ? 32 : 0;
    for (unsigned i = 0; i < model.conditions.size(); ++i) {
        model.conditions[i] = app->getMemory<Word>(0x6fd4c0 + 4 * i);
        if (model.conditions[i])
            required |= 1u << i;
    }
    std::string indices = "[";
    int ready = 1;
    for (unsigned i = 0; i < model.roundCount; ++i) {
        const unsigned row = model.rounds[i];
        const auto* track = model.at(row);
        if (!track)
            return false;
        if (row == 8 && !app->getMemory<Word>(0x6fd2ac)) {
            model.error = 4;
            return false;
        }
        if (track->id.empty())
            continue;
        if (required & ~track->variants) {
            model.error = 4;
            return false;
        }
        const unsigned index = row - originalCount;
        if (indices.size() > 1)
            indices += ',';
        indices += std::to_string(index);
#ifdef __EMSCRIPTEN__
        ready = std::min(ready, MAIN_THREAD_EM_ASM_INT({
            return Module.nfsCustomTracks?.prepare($0, true) ?? -1;
        }, index));
#endif
    }
    indices += ']';
#ifdef __EMSCRIPTEN__
    MAIN_THREAD_EM_ASM({ Module.nfsCustomTracks?.retain(JSON.parse(UTF8ToString($0))); }, indices.c_str());
#endif
    if (ready != 1) {
        model.error = ready < 0 ? 3 : 2;
        return false;
    }
    model.laps = std::max(1u, Word(app->getMemory<Word>(0x6fd4b4)));
    model.error = 0;
    model.racing = true;
    model.raceRound = 0;
    activateTrack(model, model.rounds[0]);
    app->getMemory<Word>(0x6fd4ac) = model.at(model.raceTrack)->profile;
    NFS_DIAGNOSTIC(std::printf("[custom-event-track] mode=%u rounds=%u row=%u profile=%u\n",
        mode, model.roundCount, model.raceTrack, model.at(model.raceTrack)->profile));
    return true;
}

} // namespace custom_event
