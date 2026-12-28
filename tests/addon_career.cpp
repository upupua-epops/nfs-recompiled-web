#define NFS_ADDON_CAREER 1
#include <lib/car_catalogue.h>
#include <cassert>
#include <filesystem>

namespace career = addon_career;

static void checkPlayerCarMenuOrder()
{
    namespace catalogue = car_catalogue;
    using Order = catalogue::CarMenuOrder;
    win32::WinApplication app;
    constexpr uint32_t name = 0x537e80;
    constexpr char playerList[] = "cars";
    for (unsigned i = 0; i < sizeof(playerList); ++i)
        app.getMemory<char>(name + i) = playerList[i];
    for (unsigned i = 0; i < catalogue::capacity; ++i) {
        app.getMemory<uint16_t>(catalogue::driverLabels + 2 * i) = catalogue::labelBase + i;
        app.getMemory<uint16_t>(catalogue::driverAllowed + 2 * i) = i == 1 || i == 3;
    }
    const auto row = [&](int32_t pos, Order order, uint32_t flags = catalogue::driverAllowed) {
        return catalogue::playerCarMenuRow(&app, name, flags, pos, order);
    };
    assert(row(0, Order::Native) == 1);
    assert(row(1, Order::Native) == 3);
    assert(row(2, Order::Native) == 0);
    assert(row(3, Order::Native) == 2);
    assert(row(-1, Order::Native) == -1);
    assert(row(catalogue::capacity, Order::Native) == catalogue::capacity);

    // Apply the next native eligibility refresh after awarding a car.
    app.getMemory<uint16_t>(catalogue::driverAllowed + 2 * 64) = 1;
    assert(row(2, Order::Native) == 64);
    assert(row(3, Order::Native) == 0);
    for (unsigned i = 0; i < catalogue::capacity; ++i) {
        assert(row(row(i, Order::Native), Order::Display) == int32_t(i));
        assert(app.getMemory<uint16_t>(catalogue::driverLabels + 2 * i) == catalogue::labelBase + i);
    }

    assert(row(0, Order::Native, catalogue::opponentAllowed) == 0);
    app.getMemory<uint32_t>(0x6fd3b0) = 2;
    assert(row(0, Order::Native) == 0);
    app.getMemory<uint32_t>(0x6fd3b0) = 1;
    assert(row(0, Order::Native) == 0);
    app.getMemory<uint32_t>(0x6fd3b0) = 0;
    app.getMemory<char>(name + 3) = '2';
    assert(row(0, Order::Native) == 0);

    // The sparse VM double shares memory across its instances.
    for (unsigned i = 0; i < catalogue::capacity; ++i) {
        app.getMemory<uint16_t>(catalogue::driverLabels + 2 * i) = 0;
        app.getMemory<uint16_t>(catalogue::driverAllowed + 2 * i) = 0;
    }
}

static void observeNativeResults()
{
    win32::WinApplication app;
    const auto word = [&app](uint32_t address) -> uint32_t& {
        return app.getMemory<uint32_t>(address);
    };
    constexpr uint32_t resultsTable = 0x5595d8;
    constexpr uint32_t worldCars = 0x6647b0;
    constexpr uint32_t carSize = 0x9ac;
    constexpr unsigned localCar = 3;
    constexpr uint32_t runner = worldCars + localCar * carSize;

    assert(career::writeText(career::manifestPath, "NFS3-REWARDS-1\tnfs3-addon-rewards-v1\n"));
    career::start(&app);
    assert(career::initialized && career::rewards.empty());

    word(0x677d30) = 8;
    word(0x6fd4b4) = 2;
    for (unsigned slot = 0; slot < 8; ++slot) {
        app.getMemory<uint16_t>(resultsTable + slot * 2) = slot;
        // A runner's roster identity differs from its world slot.
        word(worldCars + slot * carSize + 0x1f0) = slot == localCar ? 0 : slot + 1;
    }
    word(runner + 0x2c4) = 3;
    word(runner + 0x228) = 17280;
    word(runner + 0x234) = 1;
    career::observeCompetitive(&app);
    word(runner + 0x234) = 2;
    word(0x7d36b4) = 2;
    career::observeCompetitive(&app);
    word(0x7d36b4) = 0;
    word(0x7a22e0) = 3;
    career::observeCompetitive(&app);
    word(0x7a22e0) = 0;
    word(0x677d30) = 4;
    career::observeCompetitive(&app);
    assert(career::results.empty());

    word(0x677d30) = 8;
    std::swap(app.getMemory<uint16_t>(resultsTable + 6), app.getMemory<uint16_t>(resultsTable + 8));
    career::observeCompetitive(&app);
    assert(career::results.at({'F', 0, 0, 0, 0}) == 5);
    std::swap(app.getMemory<uint16_t>(resultsTable + 6), app.getMemory<uint16_t>(resultsTable + 8));
    career::observeCompetitive(&app);
    assert(career::results.at({'F', 0, 0, 0, 0}) == 4);
    career::finish(&app);

    // The published a003/a026 condition allows any track, difficulty and
    // variant, with one native Knockout round advanced.
    const career::Clause advance{'K', 4, 511, 3, 15, 0, 1};
    word(0x6fd3b8) = 2;
    std::swap(app.getMemory<uint16_t>(resultsTable + 6), app.getMemory<uint16_t>(resultsTable + 14));
    career::observeCompetitive(&app);
    assert(career::progress(advance) == 0);
    std::swap(app.getMemory<uint16_t>(resultsTable + 12), app.getMemory<uint16_t>(resultsTable + 14));
    word(runner + 0x2c4) = 2;
    career::observeCompetitive(&app);
    assert(career::progress(advance) == 0);
    word(runner + 0x2c4) = 3;
    career::observeCompetitive(&app);
    career::finish(&app);
    assert(career::progress(advance) == 1 && career::grants.empty());
}

static void observePursuitAndTrophies()
{
    win32::WinApplication app;
    const auto word = [&app](uint32_t address) -> uint32_t& {
        return app.getMemory<uint32_t>(address);
    };
    constexpr uint32_t mode = 0x6fd3b8, track = 0x6fd4ac, skill = 0x6fd470;
    constexpr uint32_t reverse = 0x6fd4c0, mirror = 0x6fd4c4;
    constexpr uint32_t topology = 0x6fd3b0, session = 0x7a22e0, quit = 0x7d36b4;
    constexpr uint32_t eaTrophies = 0x6fd2a8, eaQuotas = 0x6fd2b0, eaEscapes = 0x6fd2b2;

    const career::Clause quotas{'Q', 8, 511, 3, 15, 0, 3};
    const career::Clause summit{'Q', 8, 128, 3, 15, 0, 1};
    const career::Clause escape{'E', 8, 511, 3, 15, 0, 1};
    const career::Clause podiums{'F', 7, 511, 2, 15, 3, 3};
    const career::Clause win{'F', 7, 511, 2, 15, 1, 1};
    const career::Clause knockout{'T', 0, 1, 0, 0, 0, 1};
    const career::Clause tournament{'T', 0, 2, 0, 0, 0, 1};
    career::rewards = {
        {"a018", {2, {podiums, win, knockout}}},
        {"a029", {2, {podiums, win, tournament}}},
        {"a043", {2, {{'F', 7, 511, 3, 15, 3, 2}, {'F', 7, 511, 2, 15, 3, 1}, escape}}},
        {"a044", {1, {{'Q', 8, 32, 3, 15, 0, 1}}}},
        {"a045", {1, {quotas, summit}}},
        {"a048", {1, {quotas, summit}}},
        {"a049", {0, {quotas}}},
    };
    word(topology) = 0;
    word(session) = 3;
    word(quit) = 0;
    word(mode) = 3;
    word(track) = 5;
    word(skill) = 0;
    word(reverse) = 0;
    word(mirror) = 0;
    word(eaTrophies) = 4;
    app.getMemory<uint16_t>(eaQuotas) = 8;
    app.getMemory<uint16_t>(eaEscapes) = 16;
    career::observePursuit(&app, 'Q');
    career::observeTrophy(&app, 0);
    word(session) = 0;
    word(quit) = 2;
    career::observePursuit(&app, 'E');
    word(quit) = 0;
    word(mode) = 0;
    career::observePursuit(&app, 'Q');
    assert(!career::progress(quotas) && !career::progress(escape) && !career::progress(knockout));

    word(mode) = 3;
    career::observePursuit(&app, 'Q');
    career::finish(&app);
    assert((career::latestAwards == std::vector<std::string>{"a044"}));
    word(skill) = 1;
    word(reverse) = 1;
    word(mirror) = 1;
    career::observePursuit(&app, 'Q');
    assert(career::results.count({'Q', 3, 5, 1, 3}));
    assert(career::countTracks(career::progress(quotas)) == 1);
    word(track) = 7;
    career::observePursuit(&app, 'Q');
    career::finish(&app);
    assert(!career::grants.count("a049"));
    word(track) = 0;
    career::observePursuit(&app, 'Q');
    career::finish(&app);
    assert((career::latestAwards == std::vector<std::string>{"a045", "a048", "a049"}));

    career::observePursuit(&app, 'E');
    career::finish(&app);
    assert((career::latestAwards == std::vector<std::string>{"a043"}));

    // Complete the Expert win and third podium after the two podiums in main.
    career::remember({'F', 1, 3, 1, 0}, 1);
    word(mode) = 2;
    career::observeTrophy(&app, 0);
    career::finish(&app);
    assert((career::latestAwards == std::vector<std::string>{"a018"}));
    word(mode) = 1;
    career::observeTrophy(&app, 1);
    career::finish(&app);
    assert((career::latestAwards == std::vector<std::string>{"a029"}));
    assert(word(eaTrophies) == 4);
    assert(app.getMemory<uint16_t>(eaQuotas) == 8);
    assert(app.getMemory<uint16_t>(eaEscapes) == 16);
    career::results.clear();
    career::grants.clear();
    assert(career::loadProfile());
    for (const auto& [id, reward] : career::rewards)
        assert(career::grants.count(id));
}

static void upgradeReachableRewards()
{
    // One eligible Expert result on each old singleton was already stored.
    // The save also carries legacy marks, a published grant and an absent ID.
    const std::string oldProfile =
        "NFS3-CAREER-1\n1 2 4\nU a003\nU z001\n"
        "F 0 2 1 0 1\nF 0 3 1 3 1\n"
        "Q 3 0 1 2 1\nQ 3 3 1 2 1\nQ 3 4 1 0 1\n";
    const auto manifest = [](unsigned civil, unsigned police) {
        return "NFS3-REWARDS-1\tnfs3-addon-rewards-v1\n"
            "\tx037\t2\t2\nF\t1\t125\t2\t15\t1\t2\nF\t1\t" + std::to_string(civil) +
            "\t2\t8\t1\t2\n\tx038\t2\t2\nQ\t8\t127\t2\t4\t0\t2\nQ\t8\t" +
            std::to_string(police) + "\t2\t9\t0\t2\n";
    };
    assert(career::writeText(career::profilePath, oldProfile) && career::loadProfile());
    const auto before = career::results;
    const std::string oldBytes = career::profileText();
    const auto install = [&](const std::string& requirements) {
        career::rewards.clear();
        assert(career::writeText(career::manifestPath, requirements));
        assert(career::loadRewards());
        career::settle(true);
    };
    install(manifest(8, 16));   // 9dad913
    install(manifest(24, 48)); // next initial circuit
    assert(career::profileText() == oldBytes);
    assert(career::countTracks(career::progress(career::rewards.at("x037").clauses[1])) == 1);
    assert(career::countTracks(career::progress(career::rewards.at("x038").clauses[1])) == 1);
    assert(!career::grants.count("x037") && !career::grants.count("x038"));

    career::remember({'F', 0, 4, 1, 3}, 1);
    career::remember({'Q', 3, 5, 1, 3}, 1);
    career::settle();
    assert((career::latestAwards == std::vector<std::string>{"x037", "x038"}));
    const std::string updated = career::profileText();

    // Reopening, rolling back, removing the cars and reinstalling keep
    // grants by ID, independent of the currently installed requirements.
    career::results.clear();
    career::grants.clear();
    assert(career::loadProfile());
    install(manifest(8, 16));
    install("NFS3-REWARDS-1\tnfs3-addon-rewards-v1\n");
    install(manifest(24, 48));
    assert(career::profileText() == updated);
    assert((career::grants == std::set<std::string>{"a003", "x037", "x038", "z001"}));
    for (const auto& [result, place] : before)
        assert(career::results.at(result) == place);
    assert(career::legacyTrophies == 1 && career::legacyQuotas == 2 && career::legacyEscapes == 4);
}

static void upgradePorscheCategory()
{
    constexpr const char* partial =
        "NFS3-CAREER-1\n0 0 0\nU a003\nQ 3 1 0 0 1\nQ 3 4 0 0 1\n";
    assert(career::writeText(career::profilePath, partial));
    assert(career::loadProfile());
    career::rewards = {{"a049", {2, {{'Q', 8, 73, 2, 12, 0, 2}, {'Q', 8, 44, 2, 9, 0, 2}}}}};
    const auto& porsche = career::rewards.at("a049");
#ifdef __EMSCRIPTEN__
    EM_ASM(({
        const values = new Map();
        globalThis.localStorage = {
            getItem: name => values.get(name) ?? null,
            setItem: (name, value) => values.set(name, value),
        };
        Module['nfsUserStorage'] = {info: () => ({root: '/nfs3-storage-test-a049'}), fileClosed: () => {}};
    }));
    career::retainPreviousPorscheQuotas();
    assert(career::previousPorscheQuotas == 18);
#else
    career::previousPorscheQuotas = 18;
#endif
    assert((career::progressCounts("a049", porsche) == std::vector<unsigned>{1, 1}));
    career::settle(true);
    assert(career::profileText() == partial);
    career::remember({'Q', 3, 6, 0, 0}, 1);
#ifdef __EMSCRIPTEN__
    career::previousPorscheQuotas = 0;
    career::retainPreviousPorscheQuotas();
    assert(career::previousPorscheQuotas == 18);
#endif
    career::remember({'Q', 3, 0, 1, 2}, 1);
    career::settle();
    assert(!career::grants.count("a049"));
    career::remember({'Q', 3, 2, 1, 0}, 1);
    career::settle();
    assert(career::grants.count("a049") && career::grants.count("a003"));
    career::previousPorscheQuotas = 0;
    assert(career::loadProfile() && career::grants.count("a049"));
    assert(career::results.count({'Q', 3, 1, 0, 0}));
    assert((career::progressCounts("a049", porsche) == std::vector<unsigned>{1, 1}));
}

static void retainPartialClassChallenge()
{
    // A qualifying old result keeps the previous challenge usable. The new
    // requirement is evaluated for both existing and newly created profiles.
    const std::string partial = "NFS3-CAREER-1\n0 0 0\nU a003\nF 0 0 0 0 3\n";
    career::rewards.clear();
    career::previousClassRewards.clear();
    career::retainedClassChallenges.clear();
    assert(career::writeText(career::profilePath, partial) && career::loadProfile());
    assert(career::writeText(career::manifestPath,
        "NFS3-REWARDS-1\tnfs3-addon-rewards-v1\n"
        "\tx009\t1\t2\nF 1 8 2 15 1 1\n~\tx009\tP\t1\t1\t1\nF 1 3 3 15 3 2\n"
        "~\tx009\tB\t2\t1\t1\nF 1 2 3 15 3 1\n"
        "\tx010\t1\t2\nF 1 8 2 15 1 1\n~\tx010\tP\t1\t1\t1\nF 1 2 3 15 3 1\n"));
    assert(career::loadRewards());
    career::retainPreviousClassChallenges();
    assert((career::retainedClassChallenges == std::set<std::pair<std::string, char>>{{"x009", 'P'}}));
    career::settle(true);
    assert(career::profileText() == partial);
    career::remember({'F', 0, 1, 0, 0}, 3);
#ifdef __EMSCRIPTEN__
    // Reopen after the new result. x010 cannot opt in after the first load.
    career::retainedClassChallenges.clear();
    career::retainPreviousClassChallenges();
    assert((career::retainedClassChallenges == std::set<std::pair<std::string, char>>{{"x009", 'P'}}));
#endif
    career::settle();
    assert(career::grants.count("x009") && !career::grants.count("x010") && career::grants.count("a003"));
    career::remember({'F', 0, 3, 1, 0}, 1);
    career::settle();
    assert(career::loadProfile() && career::grants.count("x009") && career::grants.count("x010"));
    assert(career::results.count({'F', 0, 0, 0, 0}) && career::results.count({'F', 0, 1, 0, 0}));
}

int main()
{
    std::filesystem::create_directories("/game/fedata/save");
    checkPlayerCarMenuOrder();
    const career::Clause hometown{'F', 1, 1, 3, 15, 4, 1};
    const career::Clause expert{'F', 7, 511, 2, 15, 3, 2};
    const career::Clause policeCounts{'Q', 8, 511, 3, 15, 0, 3};
    const career::Clause expertPolice{'Q', 8, 511, 2, 15, 0, 3};
    assert(hometown.valid() && expert.valid() && policeCounts.valid());

    // Results exist before a catalogue does.
    observeNativeResults();
    career::remember({'F', 0, 0, 0, 0}, 6);
    career::settle();
    assert(career::grants.empty() && !career::dirty);
    career::results.clear();
    assert(career::loadProfile());
    assert(career::progress(hometown) == 1);

    // Installing multiple cars with the same requirement grants them together.
    career::rewards = {{"a001", {0, {hometown}}}, {"a005", {0, {hometown}}}};
    career::settle(true);
    assert(career::awardRevision == 1 && career::latestAwards.size() == 2);
    assert(career::grants.count("a001") && career::grants.count("a005"));
    career::rewards.clear();
    career::grants.clear();
    assert(career::loadProfile() && career::grants.size() == 2);
    career::rewards.emplace("a001", career::Reward{0, {hometown}});
    career::settle(true);
    assert(career::awardRevision == 1);

    assert(career::writeText(career::manifestPath,
        "NFS3-REWARDS-1\tnfs3-addon-rewards-v1\n"
        "\ta003\t1\t2\nK\t4\t511\t3\t15\t0\t1\n"
        "\ta026\t1\t2\nK\t4\t511\t3\t15\t0\t1\n"));
    career::rewards.clear();
    assert(career::loadRewards());
    career::settle(true);
    assert(career::awardRevision == 2);
    assert((career::latestAwards == std::vector<std::string>{"a003", "a026"}));
    career::grants.clear();
    assert(career::loadProfile() && career::grants.count("a003") && career::grants.count("a026"));

    win32::WinApplication app;
    car_catalogue::installed = {{"a003", "none"}, {"a026", "none"}, {"a049", "none"}};
    app.getMemory<uint32_t>(0x6fd3b0) = 0;
    assert(car_catalogue::allowed(&app, "a003"));
    assert(car_catalogue::allowed(&app, "a026"));
    assert(!car_catalogue::allowed(&app, "a049"));
    app.getMemory<uint32_t>(0x6fd3b0) = 2;
    app.getMemory<uint32_t>(0x55e71c) = 1;
    app.getMemory<uint32_t>(0x7a22e0) = 3;
    app.getMemory<uint32_t>(0x7a22e4) = 1;
    assert(car_catalogue::allowed(&app, "a049"));
    assert(!car_catalogue::allowed(&app, "none"));
    assert(!career::grants.count("a049"));

    // Circuit identity is counted once across modes and variants.
    career::remember({'F', 0, 1, 1, 3}, 2);
    career::remember({'F', 1, 1, 1, 0}, 1);
    assert(career::countTracks(career::progress(expert)) == 1);
    career::remember({'F', 1, 2, 1, 0}, 3);
    assert(career::countTracks(career::progress(expert)) == 2);

    // An imported quota does not attest to an Expert result.
    career::legacyQuotas = 7;
    assert(career::countTracks(career::progress(policeCounts)) == 3);
    assert(career::progress(expertPolice) == 0);
    career::legacyQuotas = 0;
    observePursuitAndTrophies();

    assert(career::writeText(career::legacyPath, "NFS3-ADDON-1\nz001\n"));
    career::importLegacy();
    assert(career::grants.count("z001"));
    career::settle();
    career::grants.clear();
    assert(career::loadProfile() && career::grants.count("z001"));
    upgradeReachableRewards();
    upgradePorscheCategory();
    retainPartialClassChallenge();
    assert(career::writeText(career::profilePath, "NFS3-CAREER-1\n0 0 0\nF 0 0 0 0 3\nF 0 0 0 0 1\n"));
    assert(!career::loadProfile());
    std::puts("PASS addon career classification, Knockout, Hot Pursuit, trophies, native saves, migration, and retention");
}
