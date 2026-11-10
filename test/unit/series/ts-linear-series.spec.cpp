#include <array>
#include <initializer_list>

#include "catch2/catch_test_macros.hpp"
#include "catch2/matchers/catch_matchers.hpp"
#include "catch2/matchers/catch_matchers_floating_point.hpp"

#include "../../../src/utils/series/ts-linear-series.h"
#include "./regression.test-cases.spec.h"

TEST_CASE("Theil Sen Linear Regression", "[regression]")
{
    const auto tsLinearTestMaxSize = 7U;
    TSLinearSeries tsReg(tsLinearTestMaxSize);

    for (const auto &testCase : testCases)
    {
        tsReg.push(testCase[1] / 1e6, testCase[0] / 1e6);
    }

    SECTION("median method should correctly calculate Median")
    {
        const auto expectedMedian = -39.37665713543009;
        REQUIRE_THAT(tsReg.median(), Catch::Matchers::WithinRel(expectedMedian, 0.0000001));
    }

    SECTION("coefficientA method should assign the median to coefficientA")
    {
        REQUIRE(tsReg.median() == tsReg.coefficientA());
    }

    SECTION("coefficientB method should calculate coefficientB correctly")
    {
        TSLinearSeries tsRegCoeffB(tsLinearTestMaxSize);

        for (const auto &testCase : testCases)
        {
            tsRegCoeffB.push(testCase[1] / 1e6, testCase[0] / 1e6);
            REQUIRE(tsRegCoeffB.coefficientB() == testCase[3]);
        }
    }

    SECTION("size method should return number of data points")
    {
        REQUIRE(tsReg.size() == tsLinearTestMaxSize);
    }

    SECTION("reset method should")
    {
        TSLinearSeries tsRegReset(tsLinearTestMaxSize);
        tsRegReset.push(1.0, 2.0);
        tsRegReset.push(2.0, 4.0);
        tsRegReset.push(3.0, 6.0);
        static_cast<void>(tsRegReset.coefficientA());
        static_cast<void>(tsRegReset.coefficientB());

        tsRegReset.reset();

        SECTION("empty the series")
        {
            REQUIRE(tsRegReset.size() == 0);
        }

        SECTION("reset coefficient A")
        {
            REQUIRE(tsRegReset.coefficientA() == 0);
        }

        SECTION("reset coefficient B")
        {
            REQUIRE(tsRegReset.coefficientB() == 0);
        }

        SECTION("fit new points as a fresh series does")
        {
            TSLinearSeries tsRegFresh(tsLinearTestMaxSize);
            for (const auto &[pointX, pointY] : std::array{std::array{1.0, 5.0}, std::array{2.0, 3.0}, std::array{3.0, 2.0}, std::array{4.0, -1.0}})
            {
                tsRegReset.push(pointX, pointY);
                tsRegFresh.push(pointX, pointY);
            }

            CHECK_THAT(tsRegReset.coefficientA(), Catch::Matchers::WithinRel(tsRegFresh.coefficientA(), 0.0000001));
            CHECK_THAT(tsRegReset.coefficientB(), Catch::Matchers::WithinRel(tsRegFresh.coefficientB(), 0.0000001));
        }
    }

    SECTION("reset method on an unbounded series should")
    {
        TSLinearSeries tsRegUnbounded(0);
        tsRegUnbounded.push(1.0, 2.0);
        tsRegUnbounded.push(2.0, 4.0);
        tsRegUnbounded.push(3.0, 6.0);

        tsRegUnbounded.reset();

        SECTION("empty the series")
        {
            REQUIRE(tsRegUnbounded.size() == 0);
        }

        SECTION("fit new points as a fresh series does")
        {
            TSLinearSeries tsRegFresh(0);
            for (const auto &[pointX, pointY] : std::array{std::array{1.0, 5.0}, std::array{2.0, 3.0}, std::array{3.0, 2.0}, std::array{4.0, -1.0}})
            {
                tsRegUnbounded.push(pointX, pointY);
                tsRegFresh.push(pointX, pointY);
            }

            CHECK_THAT(tsRegUnbounded.coefficientA(), Catch::Matchers::WithinRel(tsRegFresh.coefficientA(), 0.0000001));
            CHECK_THAT(tsRegUnbounded.coefficientB(), Catch::Matchers::WithinRel(tsRegFresh.coefficientB(), 0.0000001));
        }
    }

    SECTION("yAtSeriesBegin method should return first Y value")
    {
        TSLinearSeries tsRegAccessor(10);

        tsRegAccessor.push(1.0, 100.0);
        tsRegAccessor.push(2.0, 200.0);
        tsRegAccessor.push(3.0, 300.0);

        REQUIRE_THAT(tsRegAccessor.yAtSeriesBegin(), Catch::Matchers::WithinRel(100.0, 0.0000001));
    }

    SECTION("xAtSeriesBegin method should return first X value")
    {
        TSLinearSeries tsRegAccessor(10);

        tsRegAccessor.push(1.0, 100.0);
        tsRegAccessor.push(2.0, 200.0);
        tsRegAccessor.push(3.0, 300.0);

        REQUIRE_THAT(tsRegAccessor.xAtSeriesBegin(), Catch::Matchers::WithinRel(1.0, 0.0000001));
    }

    SECTION("xAtSeriesEnd method should return last X value")
    {
        TSLinearSeries tsRegAccessor(10);

        tsRegAccessor.push(1.0, 100.0);
        tsRegAccessor.push(2.0, 200.0);
        tsRegAccessor.push(3.0, 300.0);

        REQUIRE_THAT(tsRegAccessor.xAtSeriesEnd(), Catch::Matchers::WithinRel(3.0, 0.0000001));
    }

    SECTION("with edge cases")
    {
        SECTION("median should return 0 for empty series")
        {
            TSLinearSeries tsRegEmpty(5);
            REQUIRE(tsRegEmpty.median() == 0.0);
        }

        SECTION("coefficientA should return 0 for empty series")
        {
            TSLinearSeries tsRegEmpty(5);
            REQUIRE(tsRegEmpty.coefficientA() == 0.0);
        }

        SECTION("coefficientB should return 0 for empty or single element series")
        {
            TSLinearSeries tsRegEmpty(5);
            REQUIRE(tsRegEmpty.coefficientB() == 0.0);

            tsRegEmpty.push(1.0, 10.0);
            REQUIRE(tsRegEmpty.coefficientB() == 0.0);
        }

        SECTION("should handle rolling window when maxSeriesLength is exceeded")
        {
            const auto maxLength = 3;
            TSLinearSeries tsRegRolling(maxLength);

            tsRegRolling.push(1.0, 10.0);
            tsRegRolling.push(2.0, 20.0);
            tsRegRolling.push(3.0, 30.0);

            REQUIRE(tsRegRolling.size() == 3);
            CHECK_THAT(tsRegRolling.xAtSeriesBegin(), Catch::Matchers::WithinRel(1.0, 0.0000001));
            CHECK_THAT(tsRegRolling.yAtSeriesBegin(), Catch::Matchers::WithinRel(10.0, 0.0000001));

            tsRegRolling.push(4.0, 40.0);

            REQUIRE(tsRegRolling.size() == 3);
            CHECK_THAT(tsRegRolling.xAtSeriesBegin(), Catch::Matchers::WithinRel(2.0, 0.0000001));
            CHECK_THAT(tsRegRolling.yAtSeriesBegin(), Catch::Matchers::WithinRel(20.0, 0.0000001));
            CHECK_THAT(tsRegRolling.xAtSeriesEnd(), Catch::Matchers::WithinRel(4.0, 0.0000001));
        }
    }
}
