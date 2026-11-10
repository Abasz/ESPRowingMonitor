// IWYU pragma: no_include <format>
#include <algorithm>
#include <iterator>
#include <span>
#include <vector>

#include "./series.h"

#include "../configuration.h"
#include "./median.h"

const Configurations::precision &Series::operator[](std::size_t index) const
{
    // NOLINTNEXTLINE(cppcoreguidelines-pro-bounds-avoid-unchecked-container-access)
    return seriesArray[index];
};

Configurations::precision Series::front() const
{
    return seriesArray.front();
}

Configurations::precision Series::back() const
{
    return seriesArray.back();
}

std::size_t Series::size() const
{
    return seriesArray.size();
}

std::size_t Series::capacity() const
{
    return seriesArray.capacity();
}

Configurations::precision Series::average() const
{
    if (seriesArray.empty())
    {
        return 0.0;
    }

    return seriesSum / static_cast<Configurations::precision>(seriesArray.size());
}

Configurations::precision Series::median() const
{
    std::vector<Configurations::precision> values(seriesArray);

    return medianInPlace(std::span(values));
}

void Series::push(const Configurations::precision value)
{
    if (maxSeriesLength > 0 && seriesArray.size() >= maxSeriesLength)
    {
        // The maximum of the array has been reached, we have to create room by removing the first value from the array
        seriesSum -= seriesArray.front();
        seriesArray.erase(std::begin(seriesArray));
    }

    // Do manual memory reallocation via reserve if size is not known for better memory management
    if (maxSeriesLength == 0 && seriesArray.capacity() < seriesArray.size() + 1)
    {
        const auto maxCapacity = std::min<unsigned int>(maxAllocationCapacity, 1'000U);

        if (seriesArray.capacity() * 2 > maxCapacity)
        {
            seriesArray.reserve(std::max<unsigned int>(maxCapacity, seriesArray.size() + 10U));
        }
    }

    seriesArray.push_back(value);
    seriesSum += value;
}

void Series::reset()
{
    seriesSum = 0;

    if (maxSeriesLength > 0)
    {
        seriesArray.clear();

        return;
    }

    std::vector<Configurations::precision> released;
    released.reserve(std::min<unsigned int>(seriesArray.size(), maxAllocationCapacity));
    seriesArray.swap(released);
}

Configurations::precision Series::sum() const
{
    return seriesSum;
}
