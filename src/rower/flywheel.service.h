#pragma once

#include <atomic>
#include <numbers>

#include "freertos/FreeRTOS.h"

#include "../utils/configuration.h"
#include "../utils/settings.model.h"
#include "./flywheel.service.interface.h"

class FlywheelService final : public IFlywheelService
{
    Configurations::precision angularDisplacementPerImpulse = (2 * std::numbers::pi_v<Configurations::precision>) / RowerProfile::Defaults::impulsesPerRevolution;

    unsigned short rotationDebounceTimeMin = RowerProfile::Defaults::rotationDebounceTimeMin;

    unsigned long lastDeltaTime = 0;
    unsigned long cleanDeltaTime = 0;
    unsigned long lastRawImpulseTime = 0;
    unsigned long lastCleanImpulseTime = 0;

    unsigned long impulseCount = 0UL;
    unsigned long long totalTime = 0ULL;

    std::atomic<bool> isDataChanged = false;

    portMUX_TYPE dataLock = portMUX_INITIALIZER_UNLOCKED;

public:
    void setup(RowerProfile::MachineSettings newMachineSettings, RowerProfile::SensorSignalSettings newSensorSignalSettings) override;
    [[nodiscard]] bool hasDataChanged() const override;
    [[nodiscard]] RowingDataModels::FlywheelData getData() override;
    void processRotation(unsigned long now) override;
};