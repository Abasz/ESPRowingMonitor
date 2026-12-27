#include <algorithm>
#include <cmath>

#include "Arduino.h"
#include "NimBLEDevice.h"

#include "../ble.enums.h"
#include "./rsc.service.h"

NimBLEService *RscService::setup(NimBLEServer *const server, NimBLECharacteristicCallbacks *const callbacks)
{
    auto *const service = server->createService(RSCSensorBleFlags::runningSpeedCadenceSvcUuid);
    measurement = service->createCharacteristic(RSCSensorBleFlags::rscMeasurementUuid, NIMBLE_PROPERTY::NOTIFY);
    measurement->setCallbacks(callbacks); // NimBLE supplies the notification CCCD.
    service->createCharacteristic(RSCSensorBleFlags::rscFeatureUuid, NIMBLE_PROPERTY::READ)
        ->setValue(RSCSensorBleFlags::rscFeaturesFlag);
    return service;
}

std::array<unsigned char, 4U> RscService::encode(const double speed, const unsigned char cadence)
{
    if (!std::isfinite(speed) || speed <= 0)
    {
        return {};
    }
    const auto encodedSpeed = static_cast<unsigned short>(std::lround(std::min(speed * 256.0, 65535.0)));
    return {
        0U,
        static_cast<unsigned char>(encodedSpeed),
        static_cast<unsigned char>(encodedSpeed >> 8U),
        static_cast<unsigned char>(encodedSpeed == 0 ? 0 : cadence),
    };
}

std::array<unsigned char, 4U> RscService::runningMeasurement(const double speed, const float multiplier)
{
    if (!std::isfinite(multiplier) || multiplier < 0.1F || multiplier > 5.0F || !std::isfinite(speed) || speed <= 0)
    {
        return {};
    }
    const auto runningSpeed = speed * multiplier;
    // Synthetic steps/min: 130 + 12 * speed in m/s, limited to 130..200.
    const auto cadence = static_cast<unsigned char>(std::lround(std::clamp(130.0 + 12.0 * runningSpeed, 130.0, 200.0)));
    return encode(runningSpeed, cadence);
}

void RscSpeed::resetSamples(const double distance, const unsigned long long revTime)
{
    sampleBegin = 0;
    sampleCount = 1;
    samples[0] = {distance, revTime};
}

double RscSpeed::smoothSpeed(const double distance, const unsigned long long revTime)
{
    if (sampleCount == samples.size())
    {
        sampleBegin = (sampleBegin + 1U) % samples.size();
        --sampleCount;
    }
    samples[(sampleBegin + sampleCount) % samples.size()] = {distance, revTime};
    ++sampleCount;

    const auto cutoff = revTime > smoothingPeriod ? revTime - smoothingPeriod : 0;
    // Keep one sample before the window boundary to interpolate irregular updates.
    while (sampleCount > 2U && samples[(sampleBegin + 1U) % samples.size()].revTime <= cutoff)
    {
        sampleBegin = (sampleBegin + 1U) % samples.size();
        --sampleCount;
    }
    auto start = samples[sampleBegin];
    if (start.revTime < cutoff)
    {
        const auto next = samples[(sampleBegin + 1U) % samples.size()];
        const auto fraction = static_cast<double>(cutoff - start.revTime) / static_cast<double>(next.revTime - start.revTime);
        start.distance += (next.distance - start.distance) * fraction;
        start.revTime = cutoff;
    }
    return (distance - start.distance) * 10000.0 / static_cast<double>(revTime - start.revTime);
}

double RscSpeed::updateSpeed(const double distance, const unsigned long long revTime, const unsigned int now, const unsigned int inactivityTimeoutMs)
{
    if (!std::isfinite(distance) || distance < 0)
    {
        initialized = false;
        rowingSpeed = 0;
        return 0;
    }

    if (!initialized || distance < previousDistance || revTime < previousRevTime)
    {
        initialized = true;
        resetSamples(distance, revTime);
        rowingSpeed = 0;
        lastProgressTime = now;
    }
    else if (distance > previousDistance && revTime > previousRevTime)
    {
        rowingSpeed = smoothSpeed(distance, revTime);
        lastProgressTime = now;
    }

    previousDistance = distance;
    previousRevTime = revTime;
    // Use wall time: the rowing clock stops advancing when sensor impulses stop.
    // Duplicate samples during recovery preserve speed until this timeout.
    if (now - lastProgressTime >= inactivityTimeoutMs)
    {
        resetSamples(distance, revTime);
        rowingSpeed = 0;
    }
    return rowingSpeed;
}

void RscService::broadcast(const BleMetricsModel::BleMetricsData &data, const float multiplier)
{
    ASSERT_SETUP_CALLED(measurement);
    const auto value = runningMeasurement(data.rowingSpeed, multiplier);
    measurement->setValue(value.data(), value.size());
    measurement->notify();
}
