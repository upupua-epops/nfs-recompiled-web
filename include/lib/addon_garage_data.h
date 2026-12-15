#pragma once

#include <lib/addon_career.h>

#include <algorithm>
#include <array>
#include <chrono>
#include <string>
#include <vector>

namespace addon_garage {

struct Car {
    std::string id;
    std::string name;
    unsigned category;
    bool police;
};

// The prepared manifest already orders names with a stable ID tie-breaker.
inline std::vector<Car> readCars(const char* path)
{
    std::ifstream file(path);
    std::string line;
    std::vector<Car> out;
    if (!std::getline(file, line) || line != "NFS3-GARAGE-1")
        return {};
    while (std::getline(file, line)) {
        if (out.size() == 80 || line.size() < 10 ||
            line[4] != '\t' || line[6] != '\t' || line[8] != '\t' ||
            line[5] < '0' || line[5] > '2' || line[7] < '0' || line[7] > '1')
            return {};
        const std::string id = line.substr(0, 4);
        if (!addon_career::validId(id) || std::any_of(out.begin(), out.end(),
                [&](const Car& car) { return car.id == id; }))
            return {};
        out.push_back({id, line.substr(9, 255), unsigned(line[5] - '0'), line[7] == '1'});
    }
    if (!file.eof() || file.bad())
        return {};
    return out;
}

inline std::vector<unsigned> groupRows(const std::vector<Car>& cars,
                                       const std::set<std::string>& grants, bool unlocked)
{
    std::vector<unsigned> rows;
    for (unsigned i = 0; i < cars.size(); ++i)
        if ((grants.count(cars[i].id) != 0) == unlocked)
            rows.push_back(i);
    return rows;
}

inline constexpr std::array<const char*, 9> tracks{
    "Hometown", "Redrock Ridge", "Atlantica", "Rocky Pass", "Country Woods",
    "Lost Canyons", "Aquatica", "Summit", "Empire City"};

inline constexpr std::array<const char*, 4> variants{
    "Normal", "Reverse", "Mirror", "Reverse + Mirror"};

inline std::string condition(const addon_career::Clause& clause)
{
    if (clause.event == 'T') {
        switch (clause.tracks) {
        case 1: return "Win Knockout on Expert";
        case 2: return "Win Tournament on Expert";
        case 4: return "Win Tournament";
        case 8: return "Earn Top Cop on all nine tracks";
        case 16: return "Earn Most Wanted on all nine tracks";
        default: return {};
        }
    }
    std::string text;
    switch (clause.event) {
    case 'F':
        text = clause.rank == 1 ? "Win" : "Finish in the top " + std::to_string(clause.rank);
        switch (clause.modes) {
        case 1: text += " in Single Race"; break;
        case 2: text += " in Tournament"; break;
        case 4: text += " in Knockout"; break;
        default: text += " in Single Race, Tournament or Knockout"; break;
        }
        break;
    case 'K': text = "Advance in Knockout"; break;
    case 'Q': text = "Meet the police quota in Hot Pursuit"; break;
    case 'E': text = "Win Hot Pursuit as the pursued racer without arrest"; break;
    default: return {};
    }
    if (clause.skills == 1)
        text += " on Beginner";
    if (clause.skills == 2)
        text += " on Expert";
    const std::string trackCount = std::to_string(clause.count) +
        (clause.count == 1 ? " track" : " distinct tracks");
    if (clause.tracks == 511) {
        text += ". Any " + trackCount;
    } else {
        text += ". " + trackCount + " from: ";
        bool first = true;
        for (unsigned i = 0; i < tracks.size(); ++i) {
            if (!(clause.tracks & (1u << i)))
                continue;
            if (!first)
                text += ", ";
            first = false;
            text += tracks[i];
        }
    }
    text += ". Variants: ";
    if (clause.variants == 15) {
        text += "Any available";
    } else {
        bool first = true;
        for (unsigned i = 0; i < variants.size(); ++i) {
            if (!(clause.variants & (1u << i)))
                continue;
            if (!first)
                text += ", ";
            first = false;
            text += variants[i];
        }
    }
    return text;
}

class Notifications {
public:
    using Clock = std::chrono::steady_clock;
    static constexpr auto duration = std::chrono::milliseconds(4400);
    static constexpr size_t pageSize = 2;
    struct Page {
        const std::string* cars = nullptr;
        size_t count = 0;
        bool firstFrame = false;
    };

    void grant(unsigned revision, const std::vector<std::string>& cars)
    {
        if (revision <= revision_ || cars.empty())
            return;
        revision_ = revision;
        batch_ = cars;
        started_ = {};
    }

    Page present(Clock::time_point now)
    {
        if (batch_.empty())
            return {};
        const bool fresh = started_ == Clock::time_point{};
        if (fresh)
            started_ = now;
        const size_t first = ((now - started_) / duration) * pageSize;
        if (first < batch_.size())
            return {batch_.data() + first, std::min(pageSize, batch_.size() - first), fresh};
        dismiss();
        return {};
    }

    void dismiss() { batch_.clear(); }

private:
    unsigned revision_ = 0;
    Clock::time_point started_{};
    std::vector<std::string> batch_;
};

} // namespace addon_garage
