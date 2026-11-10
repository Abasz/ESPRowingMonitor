#include "catch2/catch_test_macros.hpp"
#include "catch2/matchers/catch_matchers.hpp"
#include "catch2/matchers/catch_matchers_floating_point.hpp"

#include "../../../src/utils/configuration.h"
#include "../../../src/utils/series/series.h"

TEST_CASE("Series")
{
    SECTION("operator[] should return the value at the given index")
    {
        Series series(5);
        series.push(1.5);
        series.push(2.5);
        series.push(3.5);

        REQUIRE_THAT(series[0], Catch::Matchers::WithinRel(1.5, 0.0000001));
        REQUIRE_THAT(series[1], Catch::Matchers::WithinRel(2.5, 0.0000001));
        REQUIRE_THAT(series[2], Catch::Matchers::WithinRel(3.5, 0.0000001));
    }

    SECTION("front method should return the first element")
    {
        Series series(5);
        series.push(10.0);
        series.push(20.0);
        series.push(30.0);

        REQUIRE_THAT(series.front(), Catch::Matchers::WithinRel(10.0, 0.0000001));
    }

    SECTION("back method should return the last element")
    {
        Series series(5);
        series.push(10.0);
        series.push(20.0);
        series.push(30.0);

        REQUIRE_THAT(series.back(), Catch::Matchers::WithinRel(30.0, 0.0000001));
    }

    SECTION("size method should return the number of elements")
    {
        Series series(10);

        CHECK(series.size() == 0);

        series.push(1.0);
        CHECK(series.size() == 1);

        series.push(2.0);
        series.push(3.0);
        CHECK(series.size() == 3);
    }

    SECTION("average method should")
    {
        SECTION("return 0 for an empty series")
        {
            Series series(5);
            REQUIRE(series.average() == 0.0);
        }

        SECTION("return the average of a populated series")
        {
            Series series(5);
            series.push(10.0);
            series.push(20.0);
            series.push(30.0);

            CHECK_THAT(series.average(), Catch::Matchers::WithinRel(20.0, 0.0000001));
        }
    }

    SECTION("median method should")
    {
        SECTION("return 0 for an empty series")
        {
            Series series(5);
            REQUIRE(series.median() == 0.0);
        }

        SECTION("return the middle element for an odd number of elements")
        {
            Series series(5);
            series.push(3.0);
            series.push(1.0);
            series.push(2.0);

            REQUIRE_THAT(series.median(), Catch::Matchers::WithinRel(2.0, 0.0000001));
        }

        SECTION("return the mean of the two middle elements for an even number of elements")
        {
            Series series(5);
            series.push(4.0);
            series.push(1.0);
            series.push(3.0);
            series.push(2.0);

            CHECK_THAT(series.median(), Catch::Matchers::WithinRel(2.5, 0.0000001));
        }
    }

    SECTION("sum method should")
    {
        SECTION("return 0 for an empty series")
        {
            Series series(5);
            REQUIRE(series.sum() == 0.0);
        }

        SECTION("return the sum of a populated series")
        {
            Series series(5);
            series.push(10.0);
            series.push(20.0);
            series.push(30.0);

            REQUIRE_THAT(series.sum(), Catch::Matchers::WithinRel(60.0, 0.0000001));
        }
    }

    SECTION("reset method should clear the series")
    {
        Series series(5);
        series.push(10.0);
        series.push(20.0);
        series.push(30.0);

        series.reset();

        CHECK(series.size() == 0);
        CHECK(series.sum() == 0.0);
        CHECK(series.average() == 0.0);
    }

    SECTION("reset method should keep the capacity of a bounded series")
    {
        Series series(5);
        series.push(10.0);
        const auto capacity = series.capacity();

        series.reset();

        REQUIRE(series.capacity() == capacity);
    }

    SECTION("when a maximum series length is given")
    {
        SECTION("roll the window once the length is exceeded")
        {
            const auto maxSeriesLength = 3;
            Series series(maxSeriesLength);

            series.push(1.0);
            series.push(2.0);
            series.push(3.0);

            REQUIRE(series.size() == 3);
            CHECK_THAT(series.sum(), Catch::Matchers::WithinRel(6.0, 0.0000001));
            CHECK_THAT(series.front(), Catch::Matchers::WithinRel(1.0, 0.0000001));

            series.push(4.0);

            REQUIRE(series.size() == 3);
            CHECK_THAT(series.sum(), Catch::Matchers::WithinRel(9.0, 0.0000001));
            CHECK_THAT(series.front(), Catch::Matchers::WithinRel(2.0, 0.0000001));
            CHECK_THAT(series.back(), Catch::Matchers::WithinRel(4.0, 0.0000001));

            series.push(5.0);

            REQUIRE(series.size() == 3);
            CHECK_THAT(series.sum(), Catch::Matchers::WithinRel(12.0, 0.0000001));
            CHECK_THAT(series.front(), Catch::Matchers::WithinRel(3.0, 0.0000001));
            CHECK_THAT(series.back(), Catch::Matchers::WithinRel(5.0, 0.0000001));
        }

        SECTION("start with a capacity of the maximum series length")
        {
            const auto maxSeriesLength = 10;
            Series series(maxSeriesLength);
            REQUIRE(series.capacity() == maxSeriesLength);
        }
    }

    SECTION("when no maximum series length is given")
    {
        const auto maxCapacity = 500U;
        Series series(0, Configurations::defaultAllocationCapacity, maxCapacity);

        SECTION("start with the default allocation capacity")
        {
            REQUIRE(series.capacity() == Configurations::defaultAllocationCapacity);
        }

        SECTION("cap the maximum capacity at 1000")
        {
            const auto extremeHighMaxCapacity = 1'200;
            Series seriesMaxCapacity(0, Configurations::defaultAllocationCapacity, extremeHighMaxCapacity);

            for (auto i = 0U; i < 999; ++i)
            {
                seriesMaxCapacity.push(0.1);
            }

            REQUIRE(seriesMaxCapacity.capacity() == 1'000);
        }

        SECTION("grow up to the maximum allocation capacity when that is below 1000")
        {
            for (auto i = 0U; i < maxCapacity - 1; ++i)
            {
                series.push(0.1);
            }
            REQUIRE(series.capacity() == maxCapacity);
        }

        SECTION("double the capacity while that stays below the maximum capacity")
        {
            const auto initialCapacity = static_cast<unsigned int>(series.capacity());
            for (auto i = 0U; i < initialCapacity + 1; ++i)
            {
                series.push(0.1);
            }
            REQUIRE(series.capacity() == initialCapacity * 2UL);
        }

        SECTION("grow to the maximum capacity when doubling would exceed it")
        {
            unsigned int capacityStep = Configurations::defaultAllocationCapacity;

            while (capacityStep <= maxCapacity / 2)
            {
                capacityStep *= 2;
            }

            for (auto i = 0U; i < capacityStep + 1; ++i)
            {
                series.push(0.1);
            }
            REQUIRE(series.capacity() == maxCapacity);
        }

        SECTION("grow the capacity by 10 beyond the maximum capacity")
        {
            for (auto i = 0U; i < maxCapacity + 1; ++i)
            {
                series.push(0.1);
            }
            REQUIRE(series.capacity() == maxCapacity + 10);
        }
    }
}
