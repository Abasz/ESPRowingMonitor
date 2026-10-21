#pragma once

#include "../utils/settings.model.h"
#include "./stroke.model.h"

class IStrokeService
{
protected:
    ~IStrokeService() = default;

public:
#if ENABLE_RUNTIME_SETTINGS
    virtual void setup(RowerProfile::MachineSettings newMachineSettings, RowerProfile::SensorSignalSettings newSensorSignalSettings, RowerProfile::DragFactorSettings newDragFactorSettings, RowerProfile::StrokePhaseDetectionSettings newStrokeDetectionSettings) = 0;
#endif
    [[nodiscard]] virtual RowingDataModels::RowingMetrics getData() const = 0;
    virtual void processData(RowingDataModels::FlywheelData data) = 0;
    virtual void processFilterBuffer() = 0;
};