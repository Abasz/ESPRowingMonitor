#include <array>
#include <initializer_list>

#include "catch2/catch_test_macros.hpp"
#include "catch2/matchers/catch_matchers.hpp"
#include "catch2/matchers/catch_matchers_floating_point.hpp"

#include "../../../src/utils/series/ts-quadratic-series.h"
#include "./regression.test-cases.spec.h"

TEST_CASE("Theil Sen Quadratic Regression", "[regression]")
{
    TSQuadraticSeries tsQuad(testMaxSize);

    for (const auto &testCase : testCases)
    {
        tsQuad.push(testCase[0] / 1e6, testCase[2]);
    }

    SECTION("firstDerivativeAtPosition should return correct values")
    {
        CHECK_THAT(tsQuad.firstDerivativeAtPosition(0), Catch::Matchers::WithinRel(51.21269541835392, 0.0000001));
        CHECK_THAT(tsQuad.firstDerivativeAtPosition(1), Catch::Matchers::WithinRel(52.632672200105446, 0.0000001));
        CHECK_THAT(tsQuad.firstDerivativeAtPosition(2), Catch::Matchers::WithinRel(54.01497821210333, 0.0000001));
        CHECK_THAT(tsQuad.firstDerivativeAtPosition(3), Catch::Matchers::WithinRel(55.36640827543397, 0.0000001));
        CHECK_THAT(tsQuad.firstDerivativeAtPosition(4), Catch::Matchers::WithinRel(56.68125896514397, 0.0000001));
        CHECK_THAT(tsQuad.firstDerivativeAtPosition(5), Catch::Matchers::WithinRel(57.96579700741671, 0.0000001));
        CHECK_THAT(tsQuad.firstDerivativeAtPosition(6), Catch::Matchers::WithinRel(59.2248456690337, 0.0000001));
        CHECK(tsQuad.firstDerivativeAtPosition(7) == 0);
        CHECK(tsQuad.firstDerivativeAtPosition(8) == 0);
    }

    SECTION("secondDerivativeAtPosition should return correct values")
    {
        const auto secondDerExpected = 35.20632687257407;
        CHECK_THAT(tsQuad.secondDerivativeAtPosition(0), Catch::Matchers::WithinRel(secondDerExpected, 0.0000001));
        CHECK_THAT(tsQuad.secondDerivativeAtPosition(1), Catch::Matchers::WithinRel(secondDerExpected, 0.0000001));
        CHECK_THAT(tsQuad.secondDerivativeAtPosition(2), Catch::Matchers::WithinRel(secondDerExpected, 0.0000001));
        CHECK_THAT(tsQuad.secondDerivativeAtPosition(3), Catch::Matchers::WithinRel(secondDerExpected, 0.0000001));
        CHECK_THAT(tsQuad.secondDerivativeAtPosition(4), Catch::Matchers::WithinRel(secondDerExpected, 0.0000001));
        CHECK_THAT(tsQuad.secondDerivativeAtPosition(5), Catch::Matchers::WithinRel(secondDerExpected, 0.0000001));
        CHECK_THAT(tsQuad.secondDerivativeAtPosition(6), Catch::Matchers::WithinRel(secondDerExpected, 0.0000001));
        CHECK(tsQuad.secondDerivativeAtPosition(7) == 0);
        CHECK(tsQuad.secondDerivativeAtPosition(8) == 0);
    }

    SECTION("should calculate correct goodness of fit")
    {
        TSQuadraticSeries tsQuadGoodness(testMaxSize);

        for (const auto &testCase : testCases)
        {
            tsQuadGoodness.push(testCase[0] / 1e6, testCase[2]);
            REQUIRE(tsQuadGoodness.goodnessOfFit() == testCase[4]);
        }
    }
}
