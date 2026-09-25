#include "catch2/catch_test_macros.hpp"

#include "../../src/utils/capture-clock.h"

TEST_CASE("CaptureClock", "[rower]")
{
    const unsigned int ticksPerMicro = CaptureClock::ticksPerMicro;
    const unsigned long long anchorMicros = 5'000'000ULL;
    const unsigned int anchorTicks = 1'000U;

    CaptureClock captureClock;

    SECTION("toMicros method should")
    {
        SECTION("anchor the first capture to the system time")
        {
            REQUIRE(captureClock.toMicros(anchorTicks, anchorMicros) == anchorMicros);
        }

        SECTION("advance by the elapsed capture ticks")
        {
            captureClock.toMicros(anchorTicks, anchorMicros);

            const auto result = captureClock.toMicros(anchorTicks + 10'000U * ticksPerMicro, anchorMicros + 10'003ULL);

            REQUIRE(result == anchorMicros + 10'000ULL);
        }

        SECTION("carry remainder ticks to the next capture")
        {
            const unsigned int oneAndHalfMicros = ticksPerMicro + ticksPerMicro / 2U;

            captureClock.toMicros(anchorTicks, anchorMicros);

            const auto first = captureClock.toMicros(anchorTicks + oneAndHalfMicros, anchorMicros + 10ULL);
            const auto second = captureClock.toMicros(anchorTicks + 2U * oneAndHalfMicros, anchorMicros + 20ULL);

            REQUIRE(first == anchorMicros + 1ULL);
            REQUIRE(second == anchorMicros + 3ULL);
        }

        SECTION("handle the capture counter wrapping around")
        {
            const unsigned int ticksBeforeWrap = 0xFFFF'FFFFU - 100U * ticksPerMicro + 1U;

            captureClock.toMicros(ticksBeforeWrap, anchorMicros);

            const auto result = captureClock.toMicros(400U * ticksPerMicro, anchorMicros + 510ULL);

            REQUIRE(result == anchorMicros + 500ULL);
        }

        SECTION("keep counting capture ticks for a gap of 50 seconds")
        {
            const unsigned long long gapMicros = 50'000'000ULL;

            captureClock.toMicros(anchorTicks, anchorMicros);

            const auto result = captureClock.toMicros(anchorTicks + static_cast<unsigned int>(gapMicros - 20ULL) * ticksPerMicro, anchorMicros + gapMicros);

            REQUIRE(result == anchorMicros + gapMicros - 20ULL);
        }

        SECTION("re-anchor to the system time after a gap longer than 50 seconds")
        {
            const unsigned long long gapMicros = 120'000'000ULL;

            captureClock.toMicros(anchorTicks, anchorMicros);

            const auto result = captureClock.toMicros(anchorTicks + 12'345U, anchorMicros + gapMicros);

            REQUIRE(result == anchorMicros + gapMicros);
        }

        SECTION("not run ahead of the system time")
        {
            captureClock.toMicros(anchorTicks, anchorMicros);

            const auto result = captureClock.toMicros(anchorTicks + 1'000U * ticksPerMicro, anchorMicros + 990ULL);

            REQUIRE(result == anchorMicros + 990ULL);
        }

        SECTION("count from the system time after pulling back")
        {
            captureClock.toMicros(anchorTicks, anchorMicros);
            captureClock.toMicros(anchorTicks + 1'000U * ticksPerMicro, anchorMicros + 990ULL);

            const auto result = captureClock.toMicros(anchorTicks + 2'000U * ticksPerMicro, anchorMicros + 2'000ULL);

            REQUIRE(result == anchorMicros + 1'990ULL);
        }
    }
}
