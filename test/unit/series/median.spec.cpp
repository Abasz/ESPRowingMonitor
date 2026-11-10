#include <array>
#include <span>
#include <vector>

#include "catch2/catch_test_macros.hpp"
#include "catch2/matchers/catch_matchers.hpp"
#include "catch2/matchers/catch_matchers_floating_point.hpp"

#include "../../../src/utils/series/median.h"

TEST_CASE("medianInPlace", "[utils]")
{
    SECTION("should return 0 for no values")
    {
        std::vector<double> values;

        REQUIRE(medianInPlace(std::span(values)) == 0.0);
    }

    SECTION("should return the only value of a single value")
    {
        std::vector<double> values{4.2};

        REQUIRE_THAT(medianInPlace(std::span(values)), Catch::Matchers::WithinRel(4.2, 0.0000001));
    }

    SECTION("should return the middle value of an odd count")
    {
        std::vector<double> values{9.0, 1.0, 5.0, 3.0, 7.0};

        REQUIRE_THAT(medianInPlace(std::span(values)), Catch::Matchers::WithinRel(5.0, 0.0000001));
    }

    SECTION("should return the mean of the two middle values of an even count")
    {
        std::vector<double> values{8.0, 2.0, 6.0, 4.0};

        REQUIRE_THAT(medianInPlace(std::span(values)), Catch::Matchers::WithinRel(5.0, 0.0000001));
    }

    SECTION("should count duplicates as separate values")
    {
        std::vector<double> values{3.0, 1.0, 3.0, 3.0, 2.0, 1.0};

        REQUIRE_THAT(medianInPlace(std::span(values)), Catch::Matchers::WithinRel(2.5, 0.0000001));
    }

    SECTION("should accept a fixed size span of floats")
    {
        std::array<float, 3> values{3.0F, 1.0F, 2.0F};

        REQUIRE_THAT(medianInPlace(std::span(values)), Catch::Matchers::WithinRel(2.0F, 0.0000001F));
    }

    SECTION("should round the midpoint of an even count of integers towards the lower middle value")
    {
        std::array<int, 4> values{7, 1, 4, 2};

        REQUIRE(medianInPlace(std::span(values)) == 3);
    }

    SECTION("should only use the values inside the span")
    {
        std::array<double, 5> values{4.0, 2.0, 100.0, 100.0, 100.0};

        REQUIRE_THAT(medianInPlace(std::span(values).first(2)), Catch::Matchers::WithinRel(3.0, 0.0000001));
    }
}
