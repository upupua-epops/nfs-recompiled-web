// Component experiment. Both endpoints use the real virtual TCP byte queues.
// The two locks model the PE region. There is no guest memory or EA protocol.
#include "../net1/stream.h"

#include <array>
#include <atomic>
#include <cassert>
#include <future>
#include <iostream>
#include <memory>
#include <string>
#include <thread>
#include <vector>

#ifdef NDEBUG
#error "Build the transport experiment with assertions enabled"
#endif

namespace {
using Bytes = std::vector<uint8_t>;

class Trace {
public:
    void event(const std::string& message) {
        std::lock_guard<std::mutex> guard(mutex);
        std::cout << ++sequence << ' ' << message << '\n';
    }
private:
    std::mutex mutex;
    unsigned sequence = 0;
};

class Section {
public:
    Section(const char* label, Trace& out) : name(label), trace(out) {}

    class Guard {
    public:
        Guard(Section& cs, const char* actor, std::promise<void>* attempt = nullptr)
            : section(cs), thread(actor) {
            section.trace.event(thread + " enter-attempt " + section.name);
            if (attempt) attempt->set_value();
            section.mutex.lock();
            section.trace.event(thread + " entered " + section.name +
                                " depth=" + std::to_string(++section.depth));
        }
        ~Guard() {
            section.trace.event(thread + " leave " + section.name +
                                " remaining-depth=" + std::to_string(--section.depth));
            section.mutex.unlock();
        }
        Guard(const Guard&) = delete;
        Guard& operator=(const Guard&) = delete;
    private:
        Section& section;
        std::string thread;
    };

private:
    std::string name;
    Trace& trace;
    std::recursive_mutex mutex;
    unsigned depth = 0;
};

std::string hex(const Bytes& bytes) {
    constexpr char digits[] = "0123456789abcdef";
    std::string result;
    for (auto b : bytes) {
        result += digits[b >> 4];
        result += digits[b & 15];
    }
    return result;
}

struct Pair {
    net1::Transport host, client;
    std::shared_ptr<net1::Stream> outgoing = host.create(), incoming = client.create();

    Pair() {
        // Start with linked streams, as in tests/net1_stream.cpp.
        // Send/recv establish all queue and credit state after this setup.
        outgoing->state = net1::Established;
        incoming->state = net1::Established;
        host.wire = [this](const net1::Message& m) { deliver(m, client, incoming->id); };
        client.wire = [this](const net1::Message& m) { deliver(m, host, outgoing->id); };
    }
private:
    static void deliver(net1::Message message, net1::Transport& destination, uint32_t id) {
        message.id = id; // the routing envelope changes endpoint ID, never the payload
        auto wire = message.encode();
        net1::Message decoded;
        assert(net1::Message::decode(wire.data(), wire.size(), decoded));
        destination.receive(decoded);
    }
};

enum class Schedule { DuringRetry, BeforeOrigin };
struct Scenario {
    const char* name;
    bool envelope;
    bool partial;
    Schedule schedule;
};

void run(const Scenario& scenario) {
    Trace trace;
    trace.event(std::string("case ") + scenario.name);
    Pair pair;
    Section shared("S", trace), input("I", trace);
    const Bytes original = {'o','p','a','q','u','e','-','b','u','f','f','e','r','!'};
    const Bytes following = {'s','e','c','o','n','d'};
    Bytes pressure(net1::Window - (scenario.partial ? 7 : original.size()), 0x55);
    for (size_t offset = 0; offset < pressure.size();) {
        int sent = pair.host.send(pair.outgoing, pressure.data() + offset, pressure.size() - offset);
        assert(sent > 0);
        offset += sent;
    }
    int accepted;
    {
        Section::Guard hold(shared, "prior-send");
        accepted = pair.host.send(pair.outgoing, original.data(), original.size());
    }
    assert(accepted == (scenario.partial ? 7 : int(original.size())));
    std::atomic<int> pending = int(original.size()) - accepted;
    trace.event("transport first bytes=" + hex(original) + " requested=" +
                std::to_string(original.size()) + " accepted=" + std::to_string(accepted) +
                " cursor=" + std::to_string(accepted) + " pending=" + std::to_string(pending));

    Bytes received;
    assert(pair.client.recv(pair.incoming, received, pressure.size(), true) == int(pressure.size()));
    assert(received == pressure && pair.outgoing->outstanding == net1::Window);
    assert(pair.client.recv(pair.incoming, received, pressure.size(), false) == int(pressure.size()));
    assert(received == pressure && pair.outgoing->outstanding == unsigned(accepted));
    trace.event("consumer generated real credit=" + std::to_string(pressure.size()));

    std::promise<void> releaseWorker, attempt, done;
    auto canRun = releaseWorker.get_future();
    auto attempted = attempt.get_future();
    auto completed = done.get_future();
    std::thread worker;
    if (scenario.partial) {
        worker = std::thread([&] {
            canRun.wait();
            {
                Section::Guard hold(shared, "drain", &attempt);
                int sent = pair.host.send(pair.outgoing, original.data() + accepted, pending);
                assert(sent == pending);
                pending -= sent;
                trace.event("transport drain accepted=" + std::to_string(sent) + " pending=0");
            }
            done.set_value();
        });
        if (scenario.schedule == Schedule::BeforeOrigin) {
            releaseWorker.set_value();
            completed.wait();
        }
    }

    bool sentFollowing = false;
    {
        std::unique_ptr<Section::Guard> envelope;
        if (scenario.envelope) envelope = std::make_unique<Section::Guard>(shared, "origin");
        Section::Guard hold(input, "origin");
        trace.event("origin pending-at-first-check=" + std::to_string(pending));
        if (scenario.partial && scenario.schedule == Schedule::DuringRetry) {
            releaseWorker.set_value();
            attempted.wait();
            if (!scenario.envelope) completed.wait();
        }
        const int pendingBeforeNext = pending;
        trace.event("origin pending-at-next-check=" + std::to_string(pendingBeforeNext));
        const bool delayedByEnvelope = scenario.envelope && scenario.partial &&
                                       scenario.schedule == Schedule::DuringRetry;
        assert((pendingBeforeNext > 0) == delayedByEnvelope);
        if (!pendingBeforeNext) {
            Section::Guard inner(shared, "origin");
            assert(pair.host.send(pair.outgoing, following.data(), following.size()) == int(following.size()));
            sentFollowing = true;
        }
    }
    if (worker.joinable()) worker.join();
    Bytes expected = original;
    if (sentFollowing) expected.insert(expected.end(), following.begin(), following.end());
    assert(pair.client.recv(pair.incoming, received, expected.size(), false) == int(expected.size()));
    assert(received == expected && pair.incoming->received.empty());
    assert(pair.outgoing->outstanding == 0 && pending == 0);
    trace.event("result following-within-region=" + std::to_string(sentFollowing) +
                " delivered=" + hex(received) + " queue=0 credit-restored=1");
}
} // namespace

int main() {
    constexpr std::array<Scenario, 6> cases{{
        {"A1-current-partial", false, true, Schedule::DuringRetry},
        {"A2-envelope-partial", true, true, Schedule::DuringRetry},
        {"A3-current-complete", false, false, Schedule::DuringRetry},
        {"A3-envelope-complete", true, false, Schedule::DuringRetry},
        {"A4-current-drained-first", false, true, Schedule::BeforeOrigin},
        {"A4-envelope-drained-first", true, true, Schedule::BeforeOrigin},
    }};
    for (auto c : cases) run(c);
    std::cout << "PASS 6/6 transport and modeled lock schedules; no guest execution\n";
}
