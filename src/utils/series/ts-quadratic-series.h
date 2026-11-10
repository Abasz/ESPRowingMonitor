// IWYU pragma: no_include <format>
#pragma once

#include <vector>

#include "../configuration.h"
#include "./series.h"
#include "./ts-linear-series.h"

class TSQuadraticSeries
{
    unsigned char maxSeriesLength;
    unsigned short maxSeriesAInnerLength = ((maxSeriesLength - 2U) * (maxSeriesLength - 1U)) / 2U;
    unsigned short maxSeriesALength;

    Configurations::precision a = 0;
    Configurations::precision b = 0;
    Configurations::precision c = 0;
    std::vector<std::vector<Configurations::precision>> seriesA;
    Series seriesX;
    Series seriesY;
    TSLinearSeries linearResidue;
    std::vector<Configurations::precision> medianBuffer;

    [[nodiscard]] Configurations::precision calculateA(unsigned char pointOne, unsigned char pointTwo, unsigned char pointThree) const;

    static constexpr unsigned short calculateMaxSeriesALength(const unsigned short seriesLength, const unsigned short seriesAInnerLength)
    {
        unsigned short baseValue = seriesAInnerLength;
        unsigned short sum = baseValue;
        for (unsigned char i = 0; i < seriesLength - 3; ++i)
        {
            baseValue -= seriesLength - i - 2;
            sum += baseValue;
        }
        return sum;
    }

    [[nodiscard]] Configurations::precision projectX(Configurations::precision pointX) const;

public:
    constexpr explicit TSQuadraticSeries(
        const unsigned char _maxSeriesLength = 0,
        const unsigned short _initialCapacity = Configurations::defaultAllocationCapacity,
        const unsigned short _maxAllocationCapacity = 1'000)
        : maxSeriesLength(_maxSeriesLength),
          maxSeriesALength(calculateMaxSeriesALength(_maxSeriesLength, maxSeriesAInnerLength)),
          seriesX(_maxSeriesLength, _initialCapacity, _maxAllocationCapacity),
          seriesY(_maxSeriesLength, _initialCapacity, _maxAllocationCapacity),
          linearResidue(_maxSeriesLength, _initialCapacity, _maxAllocationCapacity)
    {
        if (_maxSeriesLength > 0)
        {
            seriesA.reserve(_maxSeriesLength - 3);
            medianBuffer.reserve(maxSeriesALength);
        }
    }

    [[nodiscard]] Configurations::precision firstDerivativeAtPosition(unsigned char position) const;
    [[nodiscard]] Configurations::precision secondDerivativeAtPosition(unsigned char position) const;
    [[nodiscard]] Configurations::precision goodnessOfFit() const;
    void push(Configurations::precision pointX, Configurations::precision pointY);
};
