#include "./capture-clock.h"

unsigned long long CaptureClock::toMicros(const unsigned int captureTicks, const unsigned long long systemMicros)
{
    if (!isAnchored)
    {
        return anchor(captureTicks, systemMicros);
    }

    // The 32-bit capture counter wraps every ~53.69 s at 80 MHz, so longer gaps are measured by the system clock instead
    if (systemMicros - lastSystemMicros > maxCaptureGapMicros)
    {
        return anchor(captureTicks, systemMicros);
    }

    const unsigned int elapsedTicks = captureTicks - lastCaptureTicks + remainderTicks;

    lastCaptureTicks = captureTicks;
    lastSystemMicros = systemMicros;
    preciseMicros += elapsedTicks / ticksPerMicro;
    remainderTicks = elapsedTicks % ticksPerMicro;

    // An anchor delayed by ISR latency must not put impulse times ahead of micros(), which callers subtract them from
    if (preciseMicros > systemMicros)
    {
        preciseMicros = systemMicros;
        remainderTicks = 0U;
    }

    return preciseMicros;
}

unsigned long long CaptureClock::anchor(const unsigned int captureTicks, const unsigned long long systemMicros)
{
    lastCaptureTicks = captureTicks;
    lastSystemMicros = systemMicros;
    preciseMicros = systemMicros;
    remainderTicks = 0U;
    isAnchored = true;

    return preciseMicros;
}
