#pragma once

#include <algorithm>
#include <concepts>
#include <cstddef>
#include <iterator>
#include <numeric>
#include <ranges>
#include <span>

// Reorders values; an even count takes the midpoint of the two middle values, which rounds towards the lower one for integers
template <typename T, std::size_t Extent>
    requires std::totally_ordered<T>
constexpr T medianInPlace(const std::span<T, Extent> values)
{
    if (values.empty())
    {
        return 0;
    }

    const auto mid = values.size() / 2;
    const auto midIterator = std::ranges::next(std::begin(values), mid);
    std::ranges::nth_element(values, midIterator);

    if ((values.size() & 1U) != 0U)
    {
        return *midIterator;
    }

    return std::midpoint(std::ranges::max(values | std::views::take(mid)), *midIterator);
}
