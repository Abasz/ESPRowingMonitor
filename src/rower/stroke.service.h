#pragma once

#include <algorithm>
#include <numbers>
#include <vector>

#include "../utils/configuration.h"
#include "../utils/enums.h"
#include "../utils/macros.h"
#include "../utils/series/cyclic-error-filter.h"
#include "../utils/series/ols-linear-series.h"
#include "../utils/series/ts-linear-series.h"
#include "../utils/series/ts-quadratic-series.h"
#include "../utils/series/weighted-average-series.h"
#include "../utils/settings.model.h"
#include "./stroke.service.interface.h"

namespace RowingDataModels
{
    struct FlywheelData;
}

class StrokeService final : public IStrokeService
{
    // Machine settings
    RowerProfile::MachineSettings machineSettings;
    RowerProfile::DragFactorSettings dragFactorSettings;
    RowerProfile::StrokePhaseDetectionSettings strokePhaseDetectionSettings;

    unsigned int rowingStoppedThresholdPeriod = RowerProfile::Defaults::rowingStoppedThresholdPeriod;

    Configurations::precision angularDisplacementPerImpulse = (2 * std::numbers::pi_v<Configurations::precision>) / machineSettings.impulsesPerRevolution;
    unsigned char absoluteMinimumRecoveryDeltaTimesSize = std::max(RowerProfile::Defaults::impulseDataArrayLength / 2 + 1, 3);

    // rower state
    CyclePhase cyclePhase = CyclePhase::Stopped;
    unsigned long long rowingTotalTime = 0ULL;
    unsigned long long rowingImpulseCount = 0UL;
    unsigned long rawImpulseCount = 0UL;
    Configurations::precision rowingTotalAngularDisplacement = 0;

    // Drive related
    unsigned long long driveStartTime = 0ULL;
    unsigned int driveDuration = 0;
    Configurations::precision driveStartAngularDisplacement = 0;
    Configurations::precision driveTotalAngularDisplacement = 0;

    // Recovery related
    unsigned long long recoveryStartTime = 0;
    unsigned int recoveryDuration = 0;
    Configurations::precision recoveryStartAngularDisplacement = 0;
    Configurations::precision recoveryTotalAngularDisplacement = 0;
    Configurations::precision recoveryStartDistance = 0;

    // metrics
    Configurations::precision distancePerAngularDisplacement = 0;
    Configurations::precision distance = 0;
    unsigned short strokeCount = 0;
    unsigned long long strokeTime = 0ULL;
    unsigned long long revTime = 0ULL;
    Configurations::precision avgStrokePower = 0;

    Configurations::precision dragCoefficient = 0;
    Configurations::precision lastValidDragCoefficient = 0;

    WeightedAverageSeries dragCoefficients = WeightedAverageSeries(RowerProfile::Defaults::dragCoefficientsArrayLength, Configurations::defaultAllocationCapacity);

    // advance metrics
    Configurations::precision currentAngularVelocity = 0;
    Configurations::precision currentAngularAcceleration = 0;
    Configurations::precision currentTorque = 0;
    Configurations::precision torqueBeforeFlank = 0;
    std::vector<float> driveHandleForces;

    std::vector<WeightedAverageSeries> angularVelocityMatrix;
    std::vector<WeightedAverageSeries> angularAccelerationMatrix;

    TSLinearSeries deltaTimes = TSLinearSeries(RowerProfile::Defaults::impulseDataArrayLength, Configurations::defaultAllocationCapacity);
    OLSLinearSeries deltaTimesSlopes = OLSLinearSeries(RowerProfile::Defaults::impulseDataArrayLength, Configurations::defaultAllocationCapacity);
    OLSLinearSeries recoveryDeltaTimes = OLSLinearSeries(0, Configurations::defaultAllocationCapacity, RowerProfile::Defaults::maxDragFactorRecoveryPeriod / RowerProfile::Defaults::rotationDebounceTimeMin / 2);
    TSQuadraticSeries angularDistances = TSQuadraticSeries(RowerProfile::Defaults::impulseDataArrayLength, Configurations::defaultAllocationCapacity);
    CyclicErrorFilter cyclicFilter = CyclicErrorFilter(
        RowerProfile::Defaults::impulsesPerRevolution,
        RowerProfile::Defaults::impulseDataArrayLength,
        RowerProfile::Defaults::cyclicErrorAggressiveness,
        Configurations::defaultAllocationCapacity,
        RowerProfile::Defaults::maxDragFactorRecoveryPeriod / RowerProfile::Defaults::rotationDebounceTimeMin / 2);

    bool isFlywheelUnpowered();
    bool isFlywheelPowered();
    [[nodiscard]] Configurations::precision calculateRecoveryGoodnessOfFit() const;
    void calculateDragCoefficient(Configurations::precision goodnessOfFit);
    void calculateAvgStrokePower();

    void driveStart();
    void driveUpdate();
    void driveEnd();
    void recoveryStart();
    void recoveryUpdate();
    void recoveryEnd();

    void updateStrokeState(RowingDataModels::FlywheelData data);
    void updatePhysics();

    void applyImpulse();
    void processDrive();
    void processRecovery();
    void processStopped();

    void logNewStrokeData() const;

public:
    StrokeService();

#if ENABLE_RUNTIME_SETTINGS
    void setup(RowerProfile::MachineSettings newMachineSettings, RowerProfile::SensorSignalSettings newSensorSignalSettings, RowerProfile::DragFactorSettings newDragFactorSettings, RowerProfile::StrokePhaseDetectionSettings newStrokeDetectionSettings) override;
#endif

    [[nodiscard]] RowingDataModels::RowingMetrics getData() const override;
    void processData(RowingDataModels::FlywheelData data) override;
    void processFilterBuffer() override;
};