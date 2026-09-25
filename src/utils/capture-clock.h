#pragma once

#include <limits>

class CaptureClock
{
    static constexpr unsigned int captureCounterBits = 32U;
    static constexpr unsigned int hzPerMhz = 1'000'000U;
    static constexpr unsigned long long maxCaptureGapMicros = 50'000'000ULL;

    unsigned int lastCaptureTicks = 0U;
    unsigned int remainderTicks = 0U;
    unsigned long long lastSystemMicros = 0ULL;
    unsigned long long preciseMicros = 0ULL;
    bool isAnchored = false;

    unsigned long long anchor(unsigned int captureTicks, unsigned long long systemMicros);

public:
    static constexpr unsigned int resolutionHz = 80'000'000U;
    static constexpr unsigned int ticksPerMicro = resolutionHz / hzPerMhz;

    static_assert(std::numeric_limits<unsigned int>::digits == captureCounterBits, "Tick arithmetic must wrap with the 32-bit capture counter");
    static_assert(resolutionHz >= hzPerMhz, "Capture resolution must be at least 1 MHz");
    static_assert(resolutionHz % hzPerMhz == 0U, "Capture resolution must be a whole number of MHz");
    static_assert(maxCaptureGapMicros * ticksPerMicro < std::numeric_limits<unsigned int>::max(), "Capture counter must not wrap within the maximum capture gap");

    unsigned long long toMicros(unsigned int captureTicks, unsigned long long systemMicros);
};
