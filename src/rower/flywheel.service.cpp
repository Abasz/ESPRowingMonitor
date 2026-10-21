#include <algorithm>
#include <atomic>
#include <numbers>
#include <utility>

#include "ArduinoLog.h"

#include "globals.h"

#include "./flywheel.service.h"

#include "../utils/configuration.h"
#include "../utils/critical-section.h"
#include "../utils/macros.h"
#include "../utils/settings.model.h"
#include "./stroke.model.h"

void FlywheelService::setup([[maybe_unused]] const RowerProfile::MachineSettings machineSettings, [[maybe_unused]] const RowerProfile::SensorSignalSettings sensorSignalSettings)
{
#if ENABLE_RUNTIME_SETTINGS
    angularDisplacementPerImpulse = (2 * std::numbers::pi_v<Configurations::precision>) / machineSettings.impulsesPerRevolution;
    rotationDebounceTimeMin = sensorSignalSettings.rotationDebounceTimeMin;
#endif

    Log.verboseln("Setup rotation capture");
    setupRotationCapture();
    Log.verboseln("Attach interrupt");
    attachRotationInterrupt();
}

RowingDataModels::FlywheelData FlywheelService::getData()
{
    const CriticalSection criticalSection(dataLock);

    isDataChanged.store(false, std::memory_order_relaxed);

    return {
        .rawImpulseCount = impulseCount,
        .deltaTime = cleanDeltaTime,
        .totalTime = totalTime,
        .totalAngularDisplacement = static_cast<Configurations::precision>(impulseCount) * angularDisplacementPerImpulse,
        .cleanImpulseTime = lastCleanImpulseTime,
        // TODO: These serve debugging purposes, may be deleted
        .rawImpulseTime = lastRawImpulseTime,
    };
}

bool FlywheelService::hasDataChanged() const
{
    return isDataChanged.load(std::memory_order_relaxed);
}

void FlywheelService::processRotation(const unsigned long now)
{
    const CriticalSection criticalSection(dataLock);

    const auto currentRawImpulseDeltaTime = now - lastRawImpulseTime;

    if (currentRawImpulseDeltaTime < rotationDebounceTimeMin)
    {
        return;
    }

    isDataChanged.store(true, std::memory_order_relaxed);

    lastRawImpulseTime = now;

    const auto currentDeltaTime = now - lastCleanImpulseTime;

    if constexpr (Configurations::isDebounceFilterEnabled)
    {
        const auto deltaTimeDiffPair = std::minmax(currentDeltaTime, lastDeltaTime);
        const auto deltaImpulseTimeDiff = deltaTimeDiffPair.second - deltaTimeDiffPair.first;

        lastDeltaTime = currentDeltaTime;
        // We disregard rotation signals that are non sensible (the absolute difference of the current and the previous deltas exceeds the current delta)
        if (deltaImpulseTimeDiff > currentDeltaTime)
        {
            return;
        }
    }

    cleanDeltaTime = currentDeltaTime;
    totalTime += cleanDeltaTime;
    ++impulseCount;
    lastCleanImpulseTime = now;
}