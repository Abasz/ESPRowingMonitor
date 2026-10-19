// IWYU pragma: no_include <format>
#pragma once

#include <vector>

#include "../../../utils/configuration.h"
#include "../callbacks/subscription-manager.callbacks.h"
#include "./extended-metrics.service.interface.h"

class NimBLECharacteristic;

class ExtendedMetricBleService final : public IExtendedMetricBleService
{
    struct ExtendedMetricsParams
    {
        NimBLECharacteristic *characteristic = nullptr;
        SubscriptionManagerCallbacks callbacks;

        Configurations::precision avgStrokePower = 0;
        unsigned int recoveryDuration = 0;
        unsigned int driveDuration = 0;
        Configurations::precision dragCoefficient = 0;

        static void task(void *parameters);

    } extendedMetricsParams;

    struct HandleForcesParams
    {
        NimBLECharacteristic *characteristic = nullptr;
        SubscriptionManagerCallbacks callbacks;

        unsigned short chunkSize = (512U - 3 - 2) / sizeof(float);
        std::vector<float> handleForces;

        static void task(void *parameters);

    } handleForcesParams;

    struct DeltaTimesParams
    {
        SubscriptionManagerCallbacks callbacks;
        NimBLECharacteristic *characteristic = nullptr;
        std::vector<unsigned long> deltaTimes;

        static void task(void *parameters);

    } deltaTimesParams;

public:
    NimBLEService *setup(NimBLEServer *server) override;

    [[nodiscard]] const std::vector<unsigned short> &getHandleForcesClientIds() const override;
    [[nodiscard]] const std::vector<unsigned short> &getDeltaTimesClientIds() const override;
    [[nodiscard]] const std::vector<unsigned short> &getExtendedMetricsClientIds() const override;

    [[nodiscard]] unsigned short calculateMtu(const std::vector<unsigned short> &clientIds) const override;

    void broadcastHandleForces(const std::vector<float> &handleForces) override;
    void broadcastDeltaTimes(const std::vector<unsigned long> &deltaTimes) override;
    void broadcastExtendedMetrics(Configurations::precision avgStrokePower, unsigned int recoveryDuration, unsigned int driveDuration, Configurations::precision dragCoefficient) override;
};
