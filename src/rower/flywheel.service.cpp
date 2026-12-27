#include <algorithm>
#include <utility>

#include "driver/gpio.h"
#include "ArduinoLog.h"

#include "globals.h"

#include "./flywheel.service.h"

#include "../utils/configuration.h"
#include "../utils/macros.h"
#include "../utils/settings.model.h"
#include "./stroke.model.h"

using std::minmax;

void FlywheelService::setup(const RowerProfile::MachineSettings machineSettings, const RowerProfile::SensorSignalSettings sensorSignalSettings)
{
#if ENABLE_RUNTIME_SETTINGS
    angularDisplacementPerImpulse = (2 * PI) / machineSettings.impulsesPerRevolution;
    rotationDebounceTimeMin = sensorSignalSettings.rotationDebounceTimeMin;
#endif

    // Input-only GPIOs (e.g., ESP32 GPIO 34-39) have no internal pull-up and require an external resistor.
    const auto sensorPinMode = GPIO_IS_VALID_OUTPUT_GPIO(Configurations::sensorPinNumber) ? INPUT_PULLUP : INPUT;
    pinMode(Configurations::sensorPinNumber, sensorPinMode);
    Log.verboseln("Attach interrupt");
    attachRotationInterrupt();
}

RowingDataModels::FlywheelData FlywheelService::getData()
{
    detachRotationInterrupt();
    isDataChanged = false;

    RowingDataModels::FlywheelData data = {
        .rawImpulseCount = impulseCount,
        .deltaTime = cleanDeltaTime,
        .totalTime = totalTime,
        .totalAngularDisplacement = totalAngularDisplacement,
        .cleanImpulseTime = lastCleanImpulseTime,
        // TODO: These serve debugging purposes, may be deleted
        .rawImpulseTime = lastRawImpulseTime,
    };
    attachRotationInterrupt();

    return data;
}

bool FlywheelService::hasDataChanged() const
{
    return isDataChanged;
}

void FlywheelService::processRotation(const unsigned long now)
{
    const auto currentRawImpulseDeltaTime = now - lastRawImpulseTime;

    if (currentRawImpulseDeltaTime < rotationDebounceTimeMin)
    {
        return;
    }

    isDataChanged = true;

    lastRawImpulseTime = now;

    const auto currentDeltaTime = now - lastCleanImpulseTime;

    if constexpr (Configurations::isDebounceFilterEnabled)
    {
        auto deltaTimeDiffPair = std::minmax<volatile unsigned long>(currentDeltaTime, lastDeltaTime);
        auto deltaImpulseTimeDiff = deltaTimeDiffPair.second - deltaTimeDiffPair.first;

        lastDeltaTime = currentDeltaTime;
        // We disregard rotation signals that are non sensible (the absolute difference of the current and the previous deltas exceeds the current delta)
        if (deltaImpulseTimeDiff > currentDeltaTime)
        {
            return;
        }
    }

    cleanDeltaTime = currentDeltaTime;
    totalTime = totalTime + cleanDeltaTime;
    impulseCount = impulseCount + 1;
    lastCleanImpulseTime = now;
    totalAngularDisplacement = totalAngularDisplacement + angularDisplacementPerImpulse;
}