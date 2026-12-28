#pragma once

#include <lib/frontend_text_ids.h>

#include <lib/addon_garage_data.h>
#include <lib/car_catalogue.h>

#include <cstdint>
#include <cstring>
#include <string_view>

namespace addon_garage {

using Word = uint32_t;
inline constexpr unsigned textBase = frontend_text_ids::garageBase;
inline constexpr unsigned maxCars = frontend_text_ids::garageCarCapacity;
inline constexpr unsigned emptyText = textBase + 3;
inline constexpr unsigned firstCarText = textBase + frontend_text_ids::garageFixedLabels;
inline constexpr std::array<const char*, 4> labels{
    "Garage", "Locked Cars", "Unlocked Cars", "No cars in this group"};
static_assert(labels.size() == frontend_text_ids::garageFixedLabels);

inline bool equals(win32::WinApplication* app, Word address, std::string_view name)
{
    return win32::MemMap::containsRange(address, name.size() + 1) &&
        !std::memcmp(&app->getMemory<char>(address), name.data(), name.size()) &&
        !app->getMemory<char>(address + name.size());
}

inline Word menuName(win32::WinApplication* app)
{
    const Word menu = app->getMemory<Word>(0x559230);
    return win32::MemMap::containsRange(menu, 0x18)
        ? Word(app->getMemory<Word>(menu + 0x14)) : 0;
}

inline int groupFromName(win32::WinApplication* app, Word name)
{
    if (!win32::MemMap::containsRange(name, 8))
        return -1;
    const auto* value = &app->getMemory<char>(name);
    return !std::memcmp(value, "garage", 6) && value[6] >= '0' &&
        value[6] <= '1' && !value[7] ? value[6] - '0' : -1;
}

inline int group(win32::WinApplication* app)
{
    return groupFromName(app, menuName(app));
}

inline bool changeGroup(win32::WinApplication* app, Word target)
{
    // At 44b87d EAX is a verified menu descriptor index below [660bb0].
    // Switching between sections uses the normal transition without adding
    // another screen to the history. Back then pops the original Game Setup.
    return group(app) >= 0 && groupFromName(app,
        app->getMemory<Word>(0x6040e4 + 36 * target)) >= 0;
}

class Menu final : public win32::GenericResource {
public:
    static inline Menu* active = nullptr;
    explicit Menu(win32::WinApplication* app) : area_(scratchOffset + stride)
    {
        cars = readCars("/game/addon-garage.tsv");
        app->getMemory<Word>(selected()) = 0;
        for (unsigned i = 0; i < labels.size(); ++i)
            put(app, text(textBase + i), labels[i]);
        for (unsigned i = 0; i < cars.size(); ++i)
            put(app, text(firstCarText + i), cars[i].name);
        active = this;
    }
    ~Menu() override { active = nullptr; }

    void refresh(win32::WinApplication* app, int activeGroup)
    {
        if (activeGroup == group_ && revision_ == addon_career::revision)
            return;
        const auto* prior = current(app);
        const unsigned row = prior ? unsigned(prior - cars.data()) : maxCars;
        group_ = activeGroup;
        revision_ = addon_career::revision;
        visible_ = groupRows(cars, addon_career::grants, activeGroup == 1);
        unsigned selection = 0;
        const auto found = std::find(visible_.begin(), visible_.end(), row);
        if (found != visible_.end())
            selection = found - visible_.begin();
        app->getMemory<Word>(selected()) = selection;
        auto* entries = &app->getMemory<uint16_t>(list());
        auto* enabled = &app->getMemory<uint16_t>(flags());
        if (visible_.empty()) {
            entries[0] = emptyText;
            entries[1] = 0;
            enabled[0] = 0;
        } else {
            for (unsigned i = 0; i < visible_.size(); ++i) {
                entries[i] = firstCarText + visible_[i];
                enabled[i] = 1;
            }
            entries[visible_.size()] = 0;
        }
    }

    const Car* current(win32::WinApplication* app) const
    {
        const Word row = app->getMemory<Word>(selected());
        return row < visible_.size() ? &cars[visible_[row]] : nullptr;
    }
    const Car* find(const std::string& id) const
    {
        const auto it = std::find_if(cars.begin(), cars.end(), [&](const Car& car) { return car.id == id; });
        return it == cars.end() ? nullptr : &*it;
    }
    Word selected() const { return area_.getBlockStart(); }
    Word list() const { return selected() + 4; }
    Word flags() const { return list() + 2 * (maxCars + 1); }
    Word text(unsigned id) const { return selected() + textOffset + stride * (id - textBase); }
    Word scratch(win32::WinApplication* app, std::string_view value) const
    {
        const Word pointer = selected() + scratchOffset;
        put(app, pointer, value);
        return pointer;
    }
    Notifications notifications;
    bool inResults = false;

private:
    static constexpr unsigned stride = 256, textOffset = 4 + 4 * (maxCars + 1);
    static constexpr unsigned scratchOffset = textOffset + stride * (labels.size() + maxCars);
    static void put(win32::WinApplication* app, Word destination, std::string_view text)
    {
        auto* target = &app->getMemory<char>(destination);
        const size_t size = std::min(text.size(), size_t(stride - 1));
        std::memcpy(target, text.data(), size);
        target[size] = 0;
    }
    win32::MemMap area_;
    std::vector<Car> cars;
    std::vector<unsigned> visible_;
    unsigned revision_ = 0;
    int group_ = -1;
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
    if (id < textBase || id >= firstCarText + maxCars)
        return false;
    cpu.eax = menu(app).text(id);
    return true;
}

enum class List { Colour, Enabled, Labels };
inline bool list(win32::WinApplication* app, x86::CPU& cpu, List kind)
{
    if (!equals(app, cpu.eax, "garagecars"))
        return false;
    auto& garage = menu(app);
    garage.refresh(app, group(app));
    if (kind == List::Labels) {
        if (!win32::MemMap::containsRange(cpu.edx, 4))
            return false;
        app->getMemory<Word>(cpu.edx) = garage.selected();
        cpu.eax = garage.list();
    } else {
        cpu.eax = kind == List::Enabled ? garage.flags() : 0;
    }
    return true;
}

inline void setupResource(win32::WinApplication* app, Word path)
{
    // 449510 passes the filename in its own 256-byte guest stack buffer.
    if (!win32::MemMap::containsRange(path, 256))
        return;
    auto* filename = &app->getMemory<char>(path);
    const auto* end = static_cast<const char*>(std::memchr(filename, 0, 256));
    constexpr std::string_view suffix = "setup.mnu";
    if (end && end - filename >= int(suffix.size()) &&
        std::string_view(end - suffix.size(), suffix.size()) == suffix)
        filename[end - filename - suffix.size() + 4] = 'x';
}

inline bool garageNavigation(win32::WinApplication* app)
{
    if (group(app) >= 0)
        return true;
    if (!equals(app, menuName(app), "setup"))
        return false;
    // The native transition dispatcher uses these two descriptor fields to
    // locate the selected widget. The setup entry only opens a read-only view.
    const Word descriptor = app->getMemory<Word>(0x559230);
    const Word first = app->getMemory<uint16_t>(descriptor + 0x18);
    const Word selected = app->getMemory<uint16_t>(descriptor + 0x1a);
    if (selected == 100 || first + selected >= 2000)
        return false;
    const Word widget = 0x604ee0 + 188 * (first + selected);
    return app->getMemory<Word>(widget) == 5 &&
        equals(app, app->getMemory<Word>(widget + 0x40), "garage0");
}

inline void beforeInput(win32::WinApplication* app)
{
    const int activeGroup = group(app);
    if (activeGroup < 0)
        return;
    auto& garage = menu(app);
    garage.refresh(app, activeGroup);
    const Word current = app->getMemory<Word>(0x559230);
    const unsigned start = app->getMemory<uint16_t>(current + 0x18);
    for (unsigned i = start; i < 2000; ++i) {
        const Word widget = 0x604ee0 + i * 188;
        if (!app->getMemory<Word>(widget))
            break;
        if (!equals(app, app->getMemory<Word>(widget + 0x10), "addon_garage_model"))
            continue;
        auto flags = app->getMemory<uint8_t>(widget + 5);
        // EA's hidethis path marks a widget with this bit.
        if (garage.current(app))
            flags &= ~0x10;
        else
            flags |= 0x10;
        break;
    }
}

inline Word previewModel(win32::WinApplication* app, Word original)
{
    const int activeGroup = group(app);
    if (activeGroup < 0)
        return original;
    auto& garage = menu(app);
    garage.refresh(app, activeGroup);
    const auto* car = garage.current(app);
    if (!car)
        return original;
    // Read the ordinal from EA's catalogue, leaving Player Car and all
    // saved configuration fields intact. The native object owns its model.
    for (Word index = 0; index < car_catalogue::capacity; ++index) {
        const Word row = app->getMemory<Word>(car_catalogue::cache + 4 * index);
        if (row && car_catalogue::fromGuid(app, row + 0x31c) == car->id)
            return index;
    }
    return original;
}

class Draw {
public:
    Draw(win32::WinApplication* app, const x86::CPU& cpu, const Menu& garage)
        : app_(app), source_(cpu), garage_(garage) {}

    void line(std::string_view value, int x, int y, Word colour) const
    {
        x86::CPU cpu = source_;
        cpu.eax = garage_.scratch(app_, value);
        cpu.edx = x;
        cpu.ebx = y;
        cpu.ecx = 0x12; // EA dropdown font
        push(cpu, colour);
        push(cpu, 0);   // Alignment
        call(cpu, 0x452190);
    }

    void panel(int x, int y, int width, int height) const
    {
        x86::CPU cpu = source_;
        cpu.eax = x;
        cpu.edx = y;
        cpu.ebx = width;
        cpu.ecx = height;
        // Colours from the original menu droplist bevel.
        for (Word colour : {0xd0000010, 0xd0000020, 0xa0000050, 0xa0000060})
            push(cpu, colour);
        call(cpu, 0x4d8ac0);
    }

    int width(std::string_view value) const
    {
        x86::CPU cpu = source_;
        cpu.eax = 0x12;
        call(cpu, 0x452100);
        cpu.eax = garage_.scratch(app_, value);
        call(cpu, 0x452020);
        return cpu.eax;
    }

    void confirm() const
    {
        x86::CPU cpu = source_;
        cpu.eax = 1; // EA droplist confirmation cue at 4626a5
        cpu.edx = 0x7f;
        call(cpu, 0x4181d0);
    }

    std::string clipped(std::string value, int limit) const
    {
        if (width(value) <= limit)
            return value;
        while (!value.empty() && width(value + "...") > limit)
            value.pop_back();
        return value + "...";
    }

private:
    void push(x86::CPU& cpu, Word value) const
    {
        cpu.esp -= 4;
        app_->getMemory<Word>(cpu.esp) = value;
    }
    void call(x86::CPU& cpu, Word address) const
    {
        // Use the same translated CALL reservation as the verified EA sites.
        cpu.esp -= 4;
        app_->dynamic_call(address, cpu);
    }
    win32::WinApplication* app_;
    const x86::CPU& source_;
    const Menu& garage_;
};

inline constexpr Word blue = 0xff649dfd, yellow = 0xffe440, grey = 0xb3b9c6;

} // namespace addon_garage

#ifdef NFS_GARAGE_RESULT_FIXTURE
#include "../../tests/fixtures/addon_garage_results.h"
#endif

namespace addon_garage {

inline void render(win32::WinApplication* app, const x86::CPU& cpu)
{
    if (!Menu::active)
        return;
    auto& garage = *Menu::active;
    const int activeGroup = group(app);
    const bool onePlayer = addon_career::onePlayer(app);
    if (!onePlayer && activeGroup < 0)
        return;
    const bool results = onePlayer && (equals(app, menuName(app), "postgame")
#ifdef NFS_GARAGE_RESULT_FIXTURE
        || testResultScreen(app, garage.inResults)
#endif
        );
    if (garage.inResults && !results)
        garage.notifications.dismiss();
    garage.inResults = results;
    const Draw draw(app, cpu, garage);
    if (results) {
        const auto page = garage.notifications.present(Notifications::Clock::now());
        if (!page.count)
            return;
        if (page.firstFrame)
            draw.confirm();
        draw.panel(350, 357, 275, 68);
        draw.line("NEW CAR UNLOCKED", 363, 366, yellow);
        for (size_t i = 0; i < page.count; ++i) {
            const auto* car = garage.find(page.cars[i]);
            if (car)
                draw.line(draw.clipped(car->name, 169) + "   Class " + "ABC"[car->category],
                          363, 386 + 15 * i, blue);
        }
        return;
    }
    if (activeGroup < 0)
        return;
    garage.refresh(app, activeGroup);
    const auto* car = garage.current(app);
    draw.line(">", 152, 115 + 35 * activeGroup, yellow);
    draw.panel(244, 253, 368, 167);
    if (!car) {
        draw.line(labels.back(), 258, 268, grey);
        return;
    }
    const bool unlocked = addon_career::grants.count(car->id);
    draw.line(draw.clipped(car->name, 340), 258, 264, unlocked ? yellow : blue);
    std::string role = std::string("Class ") + "ABC"[car->category] +
        (car->police ? "   Police" : "   Civilian") + (unlocked ? "   Unlocked" : "   Locked");
    draw.line(role, 258, 285, unlocked ? blue : grey);
    const auto reward = addon_career::rewards.find(car->id);
    if (reward == addon_career::rewards.end())
        return;
    struct RequirementLine {
        std::string text;
        std::string progress;
        bool complete = false;
    };
    std::vector<RequirementLine> lines;
    const auto counts = addon_career::progressCounts(car->id, reward->second);
    for (size_t i = 0; i < reward->second.clauses.size(); ++i) {
        const auto& clause = reward->second.clauses[i];
        const auto count = counts[i];
        std::string sentence = condition(clause);
        while (draw.width(sentence) > 300) {
            auto split = sentence.rfind(' ');
            while (split != std::string::npos && draw.width(sentence.substr(0, split)) > 300)
                split = split ? sentence.rfind(' ', split - 1) : std::string::npos;
            if (split == std::string::npos)
                break;
            lines.push_back({sentence.substr(0, split), {}});
            sentence.erase(0, split + 1);
        }
        lines.push_back({sentence, std::to_string(count) + "/" + std::to_string(clause.count),
                         count == clause.count});
    }
    if (addon_career::revisedPorsche(car->id, reward->second) && addon_career::previousPorscheQuotas && !unlocked)
        lines.push_back({"Includes previous police quota credit", {}});
    if (const auto [credited, needed] = addon_career::retainedClassProgress(car->id); needed && !unlocked) {
        lines.push_back({"Previous challenge is still eligible", std::to_string(credited) + "/" + std::to_string(needed)});
    }
    constexpr int top = 309, bottom = 405;
    const int step = lines.size() <= 1 ? 15 : std::min(15, (bottom - top) / int(lines.size() - 1));
    int y = top;
    for (const auto& line : lines) {
        draw.line(line.text, 258, y, blue);
        if (!line.progress.empty())
            draw.line(line.progress, 565, y, line.complete ? yellow : grey);
        y += step;
    }
}

inline void finish(win32::WinApplication* app)
{
    const unsigned before = addon_career::awardRevision;
    addon_career::finish(app);
    if (addon_career::awardRevision != before)
        menu(app).notifications.grant(addon_career::awardRevision, addon_career::latestAwards);
}

} // namespace addon_garage
