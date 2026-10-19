#pragma once

#include <vector>

#include "NimBLEDevice.h"

#include "../../../utils/configuration.h"

class IExtendedMetricBleService
{
protected:
    ~IExtendedMetricBleService() = default;

public:
    virtual NimBLEService *setup(NimBLEServer *server) = 0;

    [[nodiscard]] virtual const std::vector<unsigned short> &getHandleForcesClientIds() const = 0;
    [[nodiscard]] virtual const std::vector<unsigned short> &getDeltaTimesClientIds() const = 0;
    [[nodiscard]] virtual const std::vector<unsigned short> &getExtendedMetricsClientIds() const = 0;

    [[nodiscard]] virtual unsigned short calculateMtu(const std::vector<unsigned short> &clientIds) const = 0;

    virtual void broadcastHandleForces(const std::vector<float> &handleForces) = 0;
    virtual void broadcastDeltaTimes(const std::vector<unsigned long> &deltaTimes) = 0;
    virtual void broadcastExtendedMetrics(Configurations::precision avgStrokePower, unsigned int recoveryDuration, unsigned int driveDuration, Configurations::precision dragCoefficient) = 0;
};
