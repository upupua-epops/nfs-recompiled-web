#pragma once

#include <lib/winapp.h>

#include <cerrno>
#include <algorithm>
#include <cstdio>
#include <fstream>
#include <map>
#include <set>
#include <sstream>
#include <string>
#include <string_view>
#include <tuple>
#include <vector>

#ifdef __EMSCRIPTEN__
#include <emscripten/threading.h>
#endif

namespace addon_career {

inline constexpr char manifestPath[] = "/game/addon-rewards.tsv";
inline constexpr char profilePath[] = "/game/fedata/save/addon-career.txt";
inline constexpr char legacyPath[] = "/game/fedata/save/addon-unlocks.txt";
inline constexpr char viewPath[] = "/nfs3-addon-rewards-view.tsv";
inline constexpr char profileHeader[] = "NFS3-CAREER-1";
inline constexpr unsigned maxGrants = 4096;

inline bool validId(const std::string& id)
{
    return id.size() == 4 && id.find_first_not_of("0123456789abcdefghijklmnopqrstuvwxyz") == std::string::npos;
}

struct Result {
    char event;
    unsigned mode, track, skill, variant;

    bool operator<(const Result& other) const
    {
        return std::tie(event, mode, track, skill, variant) <
               std::tie(other.event, other.mode, other.track, other.skill, other.variant);
    }

    bool valid(unsigned value) const
    {
        if (track > 8 || skill > 1 || variant > 3)
            return false;
        switch (event) {
        case 'F': return mode <= 2 && value >= 1 && value <= 16;
        case 'K': return mode == 2 && value == 1;
        case 'Q': case 'E': return mode == 3 && value == 1;
        case 'T': return mode == 0 && skill == 0 && variant == 0 && value == 1 &&
                         (track == 0 || track == 1 || track == 2 || track == 3 || track == 4);
        default: return false;
        }
    }
};

struct Clause {
    char event;
    unsigned modes, tracks, skills, variants, rank, count;

    bool valid() const
    {
        if (event == 'T')
            return modes == 0 && skills == 0 && variants == 0 && rank == 0 && count == 1 &&
                   (tracks == 1 || tracks == 2 || tracks == 4 || tracks == 8 || tracks == 16);
        if (!tracks || tracks > 511 || !skills || skills > 3 || !variants || variants > 15 ||
            !count || count > 9)
            return false;
        if (event == 'F')
            return modes && modes <= 7 && rank && rank <= 16;
        return rank == 0 && ((event == 'K' && modes == 4) ||
                            ((event == 'Q' || event == 'E') && modes == 8));
    }
};

struct Reward {
    unsigned tier;
    std::vector<Clause> clauses;
};

struct ArchivedReward {
    unsigned revision;
    Reward reward;
};

inline std::map<Result, unsigned> results;
inline std::set<std::string> grants;
inline std::map<std::string, Reward> rewards;
inline std::map<std::string, std::map<char, ArchivedReward>> previousClassRewards;
inline std::set<std::pair<std::string, char>> retainedClassChallenges;
inline unsigned legacyTrophies = 0, legacyQuotas = 0, legacyEscapes = 0;
inline unsigned previousPorscheQuotas = 0;
inline unsigned revision = 0, awardRevision = 0;
inline std::vector<std::string> latestAwards;
inline bool initialized = false, readable = true, dirty = false, writeFailed = false;

template<class... Fields>
bool parse(const std::string& line, Fields&... fields)
{
    std::istringstream input(line);
    if (!(input >> ... >> fields))
        return false;
    return input.peek() == std::char_traits<char>::eof();
}

inline bool loadRewards()
{
    std::ifstream file(manifestPath);
    std::string line;
    if (!std::getline(file, line) || line != "NFS3-REWARDS-1\tnfs3-addon-rewards-v1")
        return false;
    while (std::getline(file, line)) {
        const bool previous = line.compare(0, 2, "~\t") == 0;
        std::string id;
        unsigned size, tier;
        unsigned retiredRevision = 0;
        char label = 0;
        if (previous) {
            if (!parse(line.substr(2), id, label, retiredRevision, size, tier) || !rewards.count(id) ||
                !retiredRevision || retiredRevision > 65535 ||
                std::string_view("ABCP").find(label) == std::string_view::npos || previousClassRewards[id].count(label))
                return false;
        } else if (line.empty() || line.front() != '\t' || !parse(line, id, size, tier) ||
                   rewards.size() >= 80 || rewards.count(id)) {
            return false;
        }
        if (!validId(id) || !size || size > 8 || tier > 2)
            return false;
        Reward reward{tier, {}};
        for (unsigned index = 0; index < size; ++index) {
            Clause clause{};
            if (!std::getline(file, line) || !parse(line, clause.event, clause.modes, clause.tracks,
                     clause.skills, clause.variants, clause.rank, clause.count) || !clause.valid())
                return false;
            reward.clauses.push_back(clause);
        }
        if (previous)
            previousClassRewards[id].emplace(label, ArchivedReward{retiredRevision, std::move(reward)});
        else
            rewards.emplace(id, std::move(reward));
    }
    return file.eof() && !file.bad();
}

inline bool loadProfile()
{
    errno = 0;
    std::ifstream file(profilePath);
    if (!file)
        return errno == ENOENT;
    std::string line;
    unsigned trophies, quotas, escapes;
    if (!std::getline(file, line) || line != profileHeader || !std::getline(file, line) ||
        !parse(line, trophies, quotas, escapes) || trophies > 31 || quotas > 511 || escapes > 511)
        return false;
    std::set<std::string> loadedGrants;
    std::map<Result, unsigned> loadedResults;
    while (std::getline(file, line)) {
        if (line.compare(0, 2, "U ") == 0) {
            const auto id = line.substr(2);
            if (!validId(id) || loadedGrants.size() >= maxGrants || !loadedGrants.insert(id).second)
                return false;
        } else {
            Result result{};
            unsigned value;
            if (!parse(line, result.event, result.mode, result.track, result.skill, result.variant, value) ||
                !result.valid(value) || !loadedResults.emplace(result, value).second)
                return false;
        }
    }
    if (!file.eof() || file.bad())
        return false;
    grants.swap(loadedGrants);
    results.swap(loadedResults);
    legacyTrophies = trophies;
    legacyQuotas = quotas;
    legacyEscapes = escapes;
    return true;
}

inline void importLegacy()
{
    std::ifstream file(legacyPath);
    if (!file)
        return;
    std::string line;
    std::set<std::string> previous;
    if (!std::getline(file, line) || line != "NFS3-ADDON-1")
        return;
    while (std::getline(file, line)) {
        if (!validId(line) || previous.size() >= maxGrants || !previous.insert(line).second)
            return;
    }
    if (!file.eof() || file.bad())
        return;
    auto merged = grants;
    merged.insert(previous.begin(), previous.end());
    if (merged.size() <= maxGrants && merged != grants) {
        grants.swap(merged);
        dirty = true;
    }
}

inline bool writeText(const char* path, const std::string& text)
{
    const std::string temporary = std::string(path) + ".tmp";
    auto* file = std::fopen(temporary.c_str(), "wb");
    if (!file)
        return false;
    const bool wrote = std::fwrite(text.data(), 1, text.size(), file) == text.size();
    const bool closed = std::fclose(file) == 0;
    if (wrote && closed && std::rename(temporary.c_str(), path) == 0)
        return true;
    std::remove(temporary.c_str());
    return false;
}

inline std::string profileText()
{
    std::ostringstream out;
    out << profileHeader << '\n' << legacyTrophies << ' ' << legacyQuotas << ' ' << legacyEscapes << '\n';
    for (const auto& id : grants)
        out << "U " << id << '\n';
    for (const auto& [r, value] : results)
        out << r.event << ' ' << r.mode << ' ' << r.track << ' ' << r.skill << ' ' << r.variant << ' ' << value << '\n';
    return out.str();
}

inline unsigned progress(const Clause& clause)
{
    unsigned tracks = 0;
    if (clause.event == 'T') {
        tracks = legacyTrophies;
        for (const auto& [r, value] : results)
            if (r.event == 'T')
                tracks |= 1u << r.track;
        return (tracks & clause.tracks) != 0;
    }
    // Old masks contain circuit credit but no difficulty/direction evidence.
    if (clause.skills == 3 && clause.variants == 15) {
        if (clause.event == 'Q') tracks = legacyQuotas;
        if (clause.event == 'E') tracks = legacyEscapes;
    }
    for (const auto& [r, value] : results) {
        if (r.event == clause.event && (clause.modes & (1u << r.mode)) &&
            (clause.skills & (1u << r.skill)) && (clause.variants & (1u << r.variant)) &&
            (clause.event != 'F' || value <= clause.rank))
            tracks |= 1u << r.track;
    }
    return tracks & clause.tracks;
}

inline unsigned countTracks(unsigned tracks)
{
    unsigned count = 0;
    while (tracks) {
        tracks &= tracks - 1;
        ++count;
    }
    return count;
}

inline std::vector<unsigned> progressCounts(const std::string& id, const Reward& reward);

inline void retainPreviousClassChallenges()
{
    for (const auto& [id, challenges] : previousClassRewards) {
        if (grants.count(id))
            continue;
        for (const auto& [label, archived] : challenges) {
            const auto counts = progressCounts(id, archived.reward);
            bool hasProgress = std::any_of(counts.begin(), counts.end(), [](unsigned count) { return count != 0; });
#ifdef __EMSCRIPTEN__
            // Record eligibility once per profile and previous challenge. Keep
            // the original EA facts and the existing career save format.
            hasProgress = MAIN_THREAD_EM_ASM_INT({
                const root = Module['nfsUserStorage']?.info().root;
                if (!root) return $3;
                const key = root + ':class-review-v1:' + UTF8ToString($0) + ':' + String.fromCharCode($1) + ':' + $2;
                try {
                    const saved = localStorage.getItem(key);
                    if (saved !== null) return Number(saved === '1');
                    localStorage.setItem(key, $3 ? '1' : '0');
                } catch (_) {}
                return $3;
            }, id.c_str(), label, archived.revision, hasProgress);
#endif
            if (hasProgress)
                retainedClassChallenges.emplace(id, label);
        }
    }
}

inline std::pair<unsigned, unsigned> retainedClassProgress(const std::string& id)
{
    const auto found = previousClassRewards.find(id);
    std::pair<unsigned, unsigned> best{};
    if (found == previousClassRewards.end())
        return best;
    for (const auto& [label, archived] : found->second) {
        if (!retainedClassChallenges.count({id, label}))
            continue;
        unsigned credited = 0, needed = 0;
        for (const auto count : progressCounts(id, archived.reward))
            credited += count;
        for (const auto& clause : archived.reward.clauses)
            needed += clause.count;
        if (!best.second || credited * best.second > best.first * needed)
            best = {credited, needed};
    }
    return best;
}

inline bool revisedPorsche(const std::string& id, const Reward& reward)
{
    return id == "a049" && reward.tier == 2 && reward.clauses.size() == 2;
}

inline void retainPreviousPorscheQuotas()
{
    const auto found = rewards.find("a049");
    if (found == rewards.end() || grants.count("a049"))
        return;
    if (!revisedPorsche(found->first, found->second)) {
        const auto history = previousClassRewards.find(found->first);
        if (history == previousClassRewards.end() || !history->second.count('A') ||
            !revisedPorsche(found->first, history->second.at('A').reward))
            return;
    }
    const auto previous = progress(Clause{'Q', 8, 511, 3, 15, 0, 3});
#ifdef __EMSCRIPTEN__
    // Store only the migration snapshot. Keep the career file and its IDBFS
    // manifest readable by both this build and the preceding build.
    previousPorscheQuotas = unsigned(MAIN_THREAD_EM_ASM_INT({
        const profile = Module['nfsUserStorage']?.info().root;
        if (!profile) return 0;
        const key = profile + ':a049-before-class-a';
        try {
            const saved = localStorage.getItem(key);
            if (saved === null) {
                localStorage.setItem(key, String($0));
                return $0;
            }
            return /^(0|[1-9][0-9]{0,2})$/.test(saved) && Number(saved) <= 511 ? Number(saved) : 0;
        } catch {
            return 0;
        }
    }, previous)) & previous;
#else
    (void)previous;
#endif
}

inline std::vector<unsigned> progressCounts(const std::string& id, const Reward& reward)
{
    std::vector<unsigned> counts;
    unsigned currentTracks = 0;
    for (const auto& clause : reward.clauses) {
        const auto tracks = progress(clause);
        counts.push_back(std::min(clause.count, countTracks(tracks)));
        currentTracks |= tracks;
    }
    if (revisedPorsche(id, reward)) {
        if (countTracks(previousPorscheQuotas) >= 3)
            return {reward.clauses[0].count, reward.clauses[1].count};
        unsigned credits = countTracks(previousPorscheQuotas & ~currentTracks);
        // Each previous distinct track can count once. Retain at least one
        // qualifying Expert quota in each group for an unfinished old reward.
        for (size_t i = 0; i < counts.size() && credits; ++i) {
            if (counts[i] < reward.clauses[i].count) {
                ++counts[i];
                --credits;
            }
        }
    }
    return counts;
}

inline void publishView()
{
    std::ostringstream out;
    out << ++revision << '\t' << awardRevision << '\t' << (readable && !writeFailed) << '\n';
    for (const auto& id : latestAwards)
        out << "+\t" << id << '\n';
    for (const auto& [id, reward] : rewards) {
        out << "@\t" << id << '\t' << grants.count(id) << '\t' << reward.tier << '\n';
        for (const auto& c : reward.clauses)
            out << c.event << '\t' << c.modes << '\t' << c.tracks << '\t' << c.skills << '\t'
                << c.variants << '\t' << c.rank << '\t' << c.count << '\t' << progress(c) << '\n';
    }
    writeText(viewPath, out.str());
}

inline void settle(bool forceView = false)
{
    std::vector<std::string> earned;
    if (readable) {
        for (const auto& [id, reward] : rewards) {
            if (grants.count(id) || grants.size() >= maxGrants)
                continue;
            bool eligible = true;
            const auto counts = progressCounts(id, reward);
            for (size_t i = 0; i < reward.clauses.size(); ++i)
                eligible &= counts[i] >= reward.clauses[i].count;
            if (!eligible) {
                const auto [credited, needed] = retainedClassProgress(id);
                eligible = needed && credited == needed;
            }
            if (eligible) {
                grants.insert(id);
                earned.push_back(id);
                dirty = true;
            }
        }
    }
    if (!earned.empty()) {
        ++awardRevision;
        latestAwards.swap(earned);
        for (const auto& id : latestAwards)
            std::printf("[addon-career] unlocked %s\n", id.c_str());
    }
    if (!dirty && !forceView)
        return;
    if (dirty && readable) {
        writeFailed = !writeText(profilePath, profileText());
        if (!writeFailed) {
            dirty = false;
#ifdef __EMSCRIPTEN__
            MAIN_THREAD_EM_ASM({
                Module['nfsUserStorage']?.fileClosed(UTF8ToString($0), false);
            }, profilePath);
#endif
        } else {
            std::fputs("[addon-career] Could not save progression\n", stderr);
        }
    }
    publishView();
}

inline void remember(Result result, unsigned value)
{
    if (!readable || !result.valid(value))
        return;
    const auto [it, inserted] = results.emplace(result, value);
    if (inserted || value < it->second) {
        it->second = value;
        dirty = true;
    }
}

inline bool onePlayer(win32::WinApplication* app)
{
    return app->getMemory<uint32_t>(0x6fd3b0) == 0 &&
           app->getMemory<uint32_t>(0x7a22e0) != 3;
}

inline void start(win32::WinApplication* app)
{
    if (initialized || !onePlayer(app))
        return;
    initialized = true;
    if (!loadRewards()) {
        rewards.clear();
        previousClassRewards.clear();
        readable = false;
        std::fputs("[addon-career] Invalid reward manifest\n", stderr);
        publishView();
        return;
    }
    readable = loadProfile();
    if (!readable)
        std::fputs("[addon-career] Invalid career profile left unchanged\n", stderr);
    importLegacy();
    if (readable) {
        // Marks imported from EA are kept separate from witnessed results.
        const unsigned trophies = app->getMemory<uint32_t>(0x6fd2a8) & 31u;
        const unsigned quotas = app->getMemory<uint16_t>(0x6fd2b0) & 511u;
        const unsigned escapes = app->getMemory<uint16_t>(0x6fd2b2) & 511u;
        unsigned observedTrophies = 0, observedQuotas = 0, observedEscapes = 0;
        for (const auto& [r, value] : results) {
            if (r.event == 'T') observedTrophies |= 1u << r.track;
            if (r.event == 'Q') observedQuotas |= 1u << r.track;
            if (r.event == 'E') observedEscapes |= 1u << r.track;
        }
        dirty |= (trophies & ~(legacyTrophies | observedTrophies)) ||
                 (quotas & ~(legacyQuotas | observedQuotas)) ||
                 (escapes & ~(legacyEscapes | observedEscapes));
        legacyTrophies |= trophies & ~observedTrophies;
        legacyQuotas |= quotas & ~observedQuotas;
        legacyEscapes |= escapes & ~observedEscapes;
        retainPreviousPorscheQuotas();
        retainPreviousClassChallenges();
    }
    settle(true);
}

inline bool genuineResults(win32::WinApplication* app)
{
    return onePlayer(app) && app->getMemory<uint32_t>(0x7d36b4) == 0;
}

inline void observeCompetitive(win32::WinApplication* app)
{
    if (!initialized || !genuineResults(app))
        return;
    const auto word = [app](uint32_t address) { return uint32_t(app->getMemory<uint32_t>(address)); };
    const unsigned mode = word(0x6fd3b8);
    const unsigned count = word(0x677d30);
    const unsigned track = word(0x6fd4ac), skill = word(0x6fd470);
    const unsigned reverse = word(0x6fd4c0), mirror = word(0x6fd4c4);
    if (mode > 2 || count < 2 || count > 16 || track > 8 || skill > 1 || reverse > 1 || mirror > 1)
        return;
    const unsigned variant = reverse | (mirror << 1);
    // Native 455c10 has sorted these entries for 44e1a0. Inspect the local
    // finisher, not the first AI row. Traffic is outside this results table.
    for (unsigned index = 0; index < count; ++index) {
        const unsigned slot = app->getMemory<uint16_t>(0x5595d8 + 2 * index);
        if (slot >= count)
            return;
        const uint32_t runner = 0x6647b0 + slot * 0x9ac;
        if (word(runner + 0x1f0) != word(0x6fd4f4))
            continue;
        const unsigned laps = word(0x6fd4b4), place = index + 1;
        if (word(runner + 0x2c4) != 3 || !laps || word(runner + 0x234) != laps || !word(runner + 0x228))
            return;
        // The final place must beat at least one real entrant to earn a rank
        // challenge. In particular a four-car field cannot award a top-four.
        if (mode == 0 && count < 5 && place != 1)
            return;
        remember({'F', mode, track, skill, variant}, place);
        if (mode == 2 && track != 8 && place < count)
            remember({'K', mode, track, skill, variant}, 1);
        std::printf("[addon-career] result mode=%u track=%u skill=%u variant=%u place=%u entrants=%u\n",
                    mode, track, skill, variant, place, count);
        return;
    }
}

inline void observePursuit(win32::WinApplication* app, char event)
{
    if (!initialized || !genuineResults(app) || app->getMemory<uint32_t>(0x6fd3b8) != 3)
        return;
    const unsigned track = app->getMemory<uint32_t>(0x6fd4ac);
    const unsigned skill = app->getMemory<uint32_t>(0x6fd470);
    const unsigned reverse = app->getMemory<uint32_t>(0x6fd4c0);
    const unsigned mirror = app->getMemory<uint32_t>(0x6fd4c4);
    if (reverse <= 1 && mirror <= 1)
        remember({event, 3, track, skill, reverse | (mirror << 1)}, 1);
}

inline void finish(win32::WinApplication* app)
{
    if (!initialized || !genuineResults(app))
        return;
    // Capture title evidence only on the native award branches below.
    // Reopening Results merely re-evaluates the same facts.
    settle();
}

inline void observeTrophy(win32::WinApplication* app, unsigned trophy)
{
    if (initialized && genuineResults(app))
        remember({'T', 0, trophy, 0, 0}, 1);
}

} // namespace addon_career
