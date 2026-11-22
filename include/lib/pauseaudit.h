#pragma once
#include <cstdint>
namespace win32::pauseaudit {
// Experimental preview only. Disabled in other profiles. No guest lock in
// publication; event recording is bounded and drops diagnostics on contention.
void enable();
void phase(unsigned reason);
bool active();
void event(unsigned stage, uint64_t a=0, uint64_t b=0, uint64_t c=0);
void key(unsigned stage, unsigned message, unsigned key, uint64_t queueAgeNs=0);
bool drivingInput();
void ipxInputSample(unsigned stage, unsigned slot, uint32_t frame, uint32_t input, uint32_t consumer);
void sleep(unsigned milliseconds);
void owner(uint64_t host, uint32_t entry);
void acquired(double elapsed, uint64_t priorHost, uint32_t priorEntry);
void hold(uint64_t host, uint32_t entry, double elapsed);
uint32_t entry();
struct ThreadScope {
    uint32_t previous;
    explicit ThreadScope(uint32_t value);
    ~ThreadScope();
};
}
