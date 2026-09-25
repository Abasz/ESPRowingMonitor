// IWYU pragma: no_include <format>
#include <array>
#include <cmath>
#include <cstddef>
#include <iterator>
#include <ranges>
#include <span>
#include <vector>

#include "Arduino.h"
#include "ArduinoLog.h"
#include "NimBLEDevice.h"

#include "./extended-metrics.service.h"

#include "../../../utils/configuration.h"
#include "../ble-metrics.model.h"
#include "../callbacks/subscription-manager.callbacks.h"

void ExtendedMetricBleService::broadcastHandleForces(const std::vector<float> &handleForces)
{
    ASSERT_SETUP_CALLED(handleForcesParams.characteristic);

    const unsigned short mtu = calculateMtu(handleForcesParams.callbacks.getClientIds());

    handleForcesParams.chunkSize = (mtu - 3U - 2U) / sizeof(float);
    handleForcesParams.handleForces = handleForces;

    const auto coreStackSize = 2'240U;
    const auto variableStackSize = mtu > handleForcesParams.handleForces.size() * sizeof(float) ? handleForcesParams.handleForces.size() * sizeof(float) : mtu;

    const auto result = xTaskCreatePinnedToCore(
        ExtendedMetricBleService::HandleForcesParams::task,
        "notifyHandleForces",
        coreStackSize + variableStackSize / 3,
        &handleForcesParams,
        1,
        nullptr,
        0);

    if (result != pdPASS)
    {
        Log.warningln("Failed to start handle forces broadcast task");
    }
}

void ExtendedMetricBleService::broadcastDeltaTimes(const std::vector<unsigned long> &deltaTimes)
{
    ASSERT_SETUP_CALLED(deltaTimesParams.characteristic);

    deltaTimesParams.deltaTimes = deltaTimes;

    const auto coreStackSize = 2'368U;

    const auto result = xTaskCreatePinnedToCore(
        ExtendedMetricBleService::DeltaTimesParams::task,
        "notifyDeltaTimes",
        coreStackSize + deltaTimesParams.deltaTimes.size() * sizeof(unsigned long) / 3,
        &deltaTimesParams,
        1,
        nullptr,
        0);

    if (result != pdPASS)
    {
        Log.warningln("Failed to start delta times broadcast task");
    }
}

void ExtendedMetricBleService::broadcastExtendedMetrics(const Configurations::precision avgStrokePower, const unsigned int recoveryDuration, const unsigned int driveDuration, const Configurations::precision dragCoefficient)
{
    ASSERT_SETUP_CALLED(extendedMetricsParams.characteristic);

    extendedMetricsParams.avgStrokePower = avgStrokePower;
    extendedMetricsParams.recoveryDuration = recoveryDuration;
    extendedMetricsParams.driveDuration = driveDuration;
    extendedMetricsParams.dragCoefficient = dragCoefficient;

    const auto coreStackSize = 2'368U;

    const auto result = xTaskCreatePinnedToCore(
        ExtendedMetricBleService::ExtendedMetricsParams::task,
        "notifyExtendedMetrics",
        coreStackSize,
        &extendedMetricsParams,
        1,
        nullptr,
        0);

    if (result != pdPASS)
    {
        Log.warningln("Failed to start extended metrics broadcast task");
    }
}

void ExtendedMetricBleService::ExtendedMetricsParams::task(void *parameters)
{
    {
        const auto *const params = static_cast<const ExtendedMetricBleService::ExtendedMetricsParams *>(parameters);
        // No copy needed, the shared parameters are only read before the first BLE call

        const auto secInMicroSec = 1e6;
        const auto avgStrokePower = static_cast<short>(std::lround(params->avgStrokePower));
        const auto recoveryDuration = static_cast<unsigned short>(std::lround(params->recoveryDuration / secInMicroSec * 4'096));
        const auto driveDuration = static_cast<unsigned short>(std::lround(params->driveDuration / secInMicroSec * 4'096));
        const auto dragFactor = static_cast<unsigned short>(std::lround(params->dragCoefficient * 1e6));

        const auto length = 8U;
        std::array<unsigned char, length> temp = {
            static_cast<unsigned char>(avgStrokePower),
            static_cast<unsigned char>(avgStrokePower >> 8),

            static_cast<unsigned char>(driveDuration),
            static_cast<unsigned char>(driveDuration >> 8),
            static_cast<unsigned char>(recoveryDuration),
            static_cast<unsigned char>(recoveryDuration >> 8),

            static_cast<unsigned char>(dragFactor),
            static_cast<unsigned char>(dragFactor >> 8),
        };

        params->characteristic->setValue(temp);
        params->characteristic->notify();
    }
    vTaskDelete(nullptr);
}

void ExtendedMetricBleService::HandleForcesParams::task(void *parameters)
{
    {
        const auto *const params = static_cast<const ExtendedMetricBleService::HandleForcesParams *>(parameters);
        // Copy before notifying in chunks, as the next broadcast overwrites the shared parameters
        const auto handleForces = params->handleForces;
        const auto chunkSize = params->chunkSize;

        const std::span<const std::byte> byteView = std::as_bytes(std::span<const float>(handleForces));

        const std::size_t chunkSizeInBytes = chunkSize * sizeof(float);
        const std::size_t totalBytes = byteView.size_bytes();
        const std::size_t split = (totalBytes + chunkSizeInBytes - 1) / chunkSizeInBytes;

        Log.verboseln("Chunk size(bytes): %u, number of chunks: %u", chunkSizeInBytes, split);

        std::vector<std::byte> buffer;
        buffer.reserve(chunkSizeInBytes + 2);

        std::size_t chunkIndex = 1;
        for (const auto &chunk : byteView | std::views::chunk(chunkSizeInBytes))
        {
            buffer.clear();

            buffer.push_back(static_cast<std::byte>(split));
            buffer.push_back(static_cast<std::byte>(chunkIndex++));

            buffer.insert(std::cend(buffer), std::cbegin(chunk), std::cend(chunk));

            params->characteristic->setValue(buffer);
            params->characteristic->notify();
        }
    }
    vTaskDelete(nullptr);
}

void ExtendedMetricBleService::DeltaTimesParams::task(void *parameters)
{
    {
        const auto *const params = static_cast<const ExtendedMetricBleService::DeltaTimesParams *>(parameters);
        // No copy needed, setValue copies the shared delta times before the notify
        const std::span<const unsigned long> deltaTimes(params->deltaTimes);
        const auto bytes = std::as_bytes(deltaTimes);
        params->characteristic->setValue(bytes);
        params->characteristic->notify();
    }
    vTaskDelete(nullptr);
}