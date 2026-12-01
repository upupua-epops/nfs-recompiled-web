#include <lib/addon_garage_data.h>

#include <cassert>
#include <cstdio>

namespace garage = addon_garage;
namespace career = addon_career;

static void alphabeticalGroups()
{
    for (const unsigned size : {0u, 1u, 10u, 49u, 80u}) {
        // Cycle through mixed categories and six extreme category/role inputs.
        for (unsigned distribution = 0; distribution <= 6; ++distribution) {
            std::string manifest("NFS3-GARAGE-1\n");
            for (unsigned i = 0; i < size; ++i) {
                const unsigned category = distribution == 6 ? i % 3 : distribution % 3;
                const unsigned role = distribution == 6 ? i % 2 : distribution / 3;
                char line[96];
                std::snprintf(line, sizeof(line), "t%03u\t%u\t%u\tTest Car %03u\n", i, category, role, i);
                manifest += line;
            }
            assert(career::writeText("/garage-fixture.tsv", manifest));
            const auto cars = garage::readCars("/garage-fixture.tsv");
            assert(cars.size() == size);
            std::set<std::string> grants;
            std::vector<unsigned> locked, unlocked;
            for (unsigned i = 0; i < cars.size(); ++i) {
                if (i % 3 == 1) {
                    grants.insert(cars[i].id);
                    unlocked.push_back(i);
                } else {
                    locked.push_back(i);
                }
            }
            assert(garage::groupRows(cars, grants, false) == locked);
            assert(garage::groupRows(cars, grants, true) == unlocked);
            if (!cars.empty()) {
                grants.insert(cars[0].id);
                locked.erase(locked.begin());
                unlocked.insert(unlocked.begin(), 0);
                assert(garage::groupRows(cars, grants, false) == locked);
                assert(garage::groupRows(cars, grants, true) == unlocked);
            }
        }
    }
    std::remove("/garage-fixture.tsv");
}

static void notifications()
{
    using Notify = garage::Notifications;
    using namespace std::chrono_literals;
    const auto now = Notify::Clock::time_point(1s);
    Notify toasts;
    assert(!toasts.present(now).count);
    toasts.grant(1, {"t001"});
    auto page = toasts.present(now);
    assert(page.count == 1 && page.cars[0] == "t001");
    assert(toasts.present(now + Notify::duration - 1ms).count == 1);
    assert(!toasts.present(now + Notify::duration).count);
    toasts.grant(1, {"t001"});
    assert(!toasts.present(now + Notify::duration).count);
    toasts.grant(2, {"t002", "t003", "t004"});
    page = toasts.present(now);
    assert(page.count == 2 && page.cars[0] == "t002" && page.cars[1] == "t003");
    page = toasts.present(now + Notify::duration);
    assert(page.count == 1 && page.cars[0] == "t004");
    toasts.dismiss();
    assert(!toasts.present(now + Notify::duration).count);
    toasts.grant(2, {"t002", "t003", "t004"});
    assert(!toasts.present(now + Notify::duration).count);
    Notify reopened;
    assert(!reopened.present(now + Notify::duration).count);
}

int main()
{
    alphabeticalGroups();
    notifications();
    const career::Clause podium{'F', 1, 1, 2, 2, 3, 1};
    assert(garage::condition(podium) == "Finish in the top 3 in Single Race at Hometown on Expert in reverse");
    assert(career::countTracks(career::progress(podium)) == 0);
    career::remember({'F', 0, 0, 1, 1}, 3);
    assert(career::countTracks(career::progress(podium)) == 1);
    std::puts("PASS alphabetical Locked/Unlocked groups at 0/1/10/49/80, live regrouping, progress and toast timing");
}
