#include "./ols-linear-series.h"

#include "../configuration.h"
#include "./series.h"

void OLSLinearSeries::reset()
{
    seriesX.reset();
    seriesXSquare.reset();
    seriesY.reset();
    seriesYSquare.reset();
    seriesXY.reset();
}

void OLSLinearSeries::push(const Configurations::precision pointX, const Configurations::precision pointY)
{
    seriesX.push(pointX);
    seriesXSquare.push(pointX * pointX);
    seriesY.push(pointY);
    seriesYSquare.push(pointY * pointY);
    seriesXY.push(pointX * pointY);
}

Configurations::precision OLSLinearSeries::yAtSeriesBegin() const
{
    return seriesY.front();
}

Configurations::precision OLSLinearSeries::xAtSeriesBegin() const
{
    return seriesX.front();
}

Configurations::precision OLSLinearSeries::xAtSeriesEnd() const
{
    return seriesX.back();
}

Configurations::precision OLSLinearSeries::slope() const
{
    const auto seriesXSize = seriesX.size();
    const auto seriesXSum = seriesX.sum();

    if (seriesXSize < 2 || seriesXSum == 0)
    {
        return 0.0;
    }

    return (static_cast<Configurations::precision>(seriesXSize) * seriesXY.sum() - seriesXSum * seriesY.sum()) / (static_cast<Configurations::precision>(seriesXSize) * seriesXSquare.sum() - seriesXSum * seriesXSum);
}

Configurations::precision OLSLinearSeries::intercept() const
{
    const auto seriesXSize = seriesX.size();

    if (seriesXSize < 2)
    {
        return 0.0;
    }

    return (seriesY.sum() - (slope() * seriesX.sum())) / static_cast<Configurations::precision>(seriesXSize);
}

Configurations::precision OLSLinearSeries::goodnessOfFit() const
{
    const auto seriesXSize = seriesX.size();
    const auto seriesXSum = seriesX.sum();

    // This function returns the R^2 as a goodness of fit indicator
    if (seriesXSize < 2 || seriesXSum == 0)
    {
        return 0;
    }

    const auto seriesYSum = seriesY.sum();
    const auto seriesXYSum = seriesXY.sum();
    const auto seriesYSquareSum = seriesYSquare.sum();

    const auto slope = (static_cast<Configurations::precision>(seriesXSize) * seriesXYSum - seriesXSum * seriesYSum) / (static_cast<Configurations::precision>(seriesXSize) * seriesXSquare.sum() - seriesXSum * seriesXSum);
    const auto intercept = (seriesYSum - (slope * seriesXSum)) / static_cast<Configurations::precision>(seriesXSize);
    const auto sse = seriesYSquareSum - (intercept * seriesYSum) - (slope * seriesXYSum);
    const auto sst = seriesYSquareSum - (seriesYSum * seriesYSum) / static_cast<Configurations::precision>(seriesXSize);
    return 1 - (sse / sst);
}

std::size_t OLSLinearSeries::size() const
{
    return seriesY.size();
}